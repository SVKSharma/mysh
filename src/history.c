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
 * There is no malloc here either: history_expand() writes into a buffer
 * owned by the caller.
 */
#include <ctype.h>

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
