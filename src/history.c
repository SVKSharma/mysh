/*
 * history.c - command memory and the ~/.mysh_history file.
 *
 * Entries live in a fixed array. When it is full the oldest entry is
 * dropped and the rest shift down, which keeps the numbering simple:
 * `history` always shows 1..N and "!n" always means the nth line of the
 * most recent listing.
 *
 * Each accepted command is appended to the file immediately instead of
 * being saved on exit, so a crash does not lose what you typed.
 *
 * The file is a log as well as a list: every line is written as
 *
 *   <epoch seconds> <tab> <command>
 *
 * so the file records when each command ran. The prefix is stripped
 * again on load, which keeps the in-memory list and the numbering that
 * `history` prints unchanged. A line without a prefix is accepted too,
 * so a file written by an older version still loads.
 *
 * There is no malloc here either: history_expand() writes into a buffer
 * owned by the caller.
 *
 * Author: Nihal (AI-assisted: yes — see docs/AI_USAGE_LOG.md)
 * OS concept: persistent command history
 */
#include <ctype.h>
#include <time.h>

#include "history.h"

static char entries[HISTORY_MAX][LINE_MAX_LEN];
static int count = 0;

static char *history_path(void)
{
    static char path[PATH_MAX];
    const char *home = getenv("HOME");

    if (!home)
        return NULL;

    snprintf(path, sizeof path, "%s/.mysh_history", home);
    return path;
}

/*
 * Add to the in-memory list only; used while loading the file too.
 * Returns 1 if the line was stored, 0 if it was empty or a duplicate.
 */
static int remember(const char *line)
{
    if (line[0] == '\0')
        return 0;

    if (count > 0 && strcmp(entries[count - 1], line) == 0)
        return 0;                     /* ignore a repeated command */

    if (count == HISTORY_MAX) {
        memmove(&entries[0], &entries[1],
                sizeof(entries[0]) * (HISTORY_MAX - 1));
        count--;
    }

    snprintf(entries[count], sizeof entries[count], "%s", line);
    count++;
    return 1;
}

void history_init(void)
{
    char *path = history_path();
    char line[LINE_MAX_LEN];
    FILE *f;

    count = 0;

    if (!path)
        return;

    f = fopen(path, "r");
    if (!f)
        return;                       /* first run: nothing to load */

    while (fgets(line, sizeof line, f)) {
        char *text = line;

        /* Drop the "<epoch>\t" prefix the logger writes. */
        if (isdigit((unsigned char)text[0])) {
            char *tab = strchr(text, '\t');

            if (tab)
                text = tab + 1;
        }

        text[strcspn(text, "\n")] = '\0';
        remember(text);
    }
    fclose(f);
}

void history_add(const char *line)
{
    char *path;
    FILE *f;
    int visible = 0;

    for (int i = 0; line[i]; i++) {
        if (!isspace((unsigned char)line[i])) {
            visible = 1;
            break;
        }
    }
    if (!visible)
        return;

    if (!remember(line))
        return;                       /* empty or repeated: not history */

    path = history_path();
    if (!path)
        return;

    f = fopen(path, "a");
    if (!f)
        return;                       /* history still works in memory */
    fprintf(f, "%ld\t%s\n", (long)time(NULL), line);
    fclose(f);
}

void history_print(void)
{
    if (count == 0) {
        printf("(history is empty)\n");
        return;
    }

    for (int i = 0; i < count; i++)
        printf("%4d  %s\n", i + 1, entries[i]);
}

/*
 * Print the history file with the timestamps that history_add wrote,
 * so `history -t` shows when each command ran.
 */
void history_print_timed(void)
{
    char *path = history_path();
    char line[LINE_MAX_LEN];
    FILE *f;
    int number = 1;

    if (!path) {
        fprintf(stderr, "mysh: history: HOME is not set\n");
        return;
    }

    f = fopen(path, "r");
    if (!f) {
        printf("(history file is empty)\n");
        return;
    }

    while (fgets(line, sizeof line, f)) {
        char stamp[32] = "(no timestamp)";
        char *text = line;
        time_t when;

        if (isdigit((unsigned char)text[0])) {
            char *tab = strchr(text, '\t');

            if (tab) {
                *tab = '\0';
                when = (time_t)strtol(text, NULL, 10);
                strftime(stamp, sizeof stamp, "%Y-%m-%d %H:%M:%S",
                         localtime(&when));
                text = tab + 1;
            }
        }

        text[strcspn(text, "\n")] = '\0';
        printf("%4d  %s  %s\n", number++, stamp, text);
    }
    fclose(f);
}

void history_search(const char *pattern)
{
    int found = 0;

    for (int i = 0; i < count; i++) {
        if (strstr(entries[i], pattern)) {
            printf("%4d  %s\n", i + 1, entries[i]);
            found = 1;
        }
    }

    if (!found)
        printf("(no match)\n");
}

int history_expand(const char *line, char *out, size_t out_size)
{
    size_t consumed;
    long number = 0;
    const char *entry;
    int written;

    if (line[0] != '!') {
        snprintf(out, out_size, "%s", line);
        return 0;
    }

    if (line[1] == '!') {
        consumed = 2;
        number = count;
    } else if (isdigit((unsigned char)line[1])) {
        char *end;

        number = strtol(line + 1, &end, 10);
        consumed = (size_t)(end - line);
    } else {
        snprintf(out, out_size, "%s", line);
        return 0;
    }

    /* "!!foo" is not an event designator; leave it alone. */
    {
        char after = line[consumed];

        if (after != '\0' && !isspace((unsigned char)after) &&
            !strchr("|<>;&", after)) {
            snprintf(out, out_size, "%s", line);
            return 0;
        }
    }

    if (number < 1 || number > count) {
        fprintf(stderr, "mysh: %.*s: event not found\n", (int)consumed, line);
        out[0] = '\0';
        return -1;
    }

    entry = entries[number - 1];
    written = snprintf(out, out_size, "%s%s", entry, line + consumed);
    if (written < 0 || (size_t)written >= out_size) {
        fprintf(stderr, "mysh: expanded command is too long\n");
        out[0] = '\0';
        return -1;
    }

    return 1;
}
