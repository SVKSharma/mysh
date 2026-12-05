/*
 * main.c - the Read-Eval-Print Loop.
 *
 * A shell is a loop:
 *
 *   1. print the prompt
 *   2. read a line
 *   3. expand history (!!, !n)
 *   4. record it
 *   5. parse it into a Pipeline
 *   6. execute it (builtin in this process, or fork + exec)
 *   7. repeat
 *
 * Everything else in the project exists to make one of those steps
 * correct. main() keeps no parsing or process logic of its own.
 *
 * Author: Showvik Sharma (AI-assisted: no)
 * OS concept: REPL and process timing
 */
#include <time.h>

#include "executor.h"
#include "history.h"
#include "jobs.h"
#include "parser.h"

int last_status = 0;

/*
 * ANSI colour for the prompt. Nothing is written to the shell's state;
 * these are just bytes the terminal interprets.
 */
#define COLOR_PATH  "\033[1;34m"      /* bold blue */
#define COLOR_RESET "\033[0m"
#define COLOR_TIME  "\033[2m"         /* dim, for the duration line */

static void print_prompt(void)
{
    char cwd[PATH_MAX];

    if (getcwd(cwd, sizeof cwd))
        printf(COLOR_PATH "mysh:%s" COLOR_RESET "$ ", cwd);
    else
        printf(COLOR_PATH "mysh" COLOR_RESET "$ ");
    fflush(stdout);
}

/*
 * Milliseconds between two clock_gettime() readings.
 *
 * CLOCK_MONOTONIC never jumps when the wall clock is adjusted, so it is
 * the right clock for measuring how long a command took.
 */
static double elapsed_ms(struct timespec *start, struct timespec *end)
{
    double seconds = (double)(end->tv_sec - start->tv_sec);
    double nanos = (double)(end->tv_nsec - start->tv_nsec);

    return seconds * 1000.0 + nanos / 1000000.0;
}

int main(void)
{
    char line[LINE_MAX_LEN];
    char expanded[LINE_MAX_LEN];
    Pipeline pipeline;

    /*
     * Unbuffered output keeps the prompt and a child's output in the
     * right order. It also means a forked child cannot inherit a
     * half-full stdout buffer and print it a second time.
     */
    setvbuf(stdout, NULL, _IONBF, 0);

    history_init();
    jobs_init();

    printf("mysh - type 'help' for commands, 'exit' to quit\n");

    for (;;) {
        char *command;
        int changed;
        int parsed;

        /* Collect background children before asking for more input. */
        jobs_reap();

        print_prompt();

        if (!fgets(line, sizeof line, stdin)) {
            if (feof(stdin))
                break;                /* Ctrl+D or end of a script */
            if (errno == EINTR) {
                clearerr(stdin);
                continue;
            }
            break;
        }

        line[strcspn(line, "\n")] = '\0';

        command = line + strspn(line, " \t");
        if (command[0] == '\0')
            continue;

        changed = history_expand(command, expanded, sizeof expanded);
        if (changed < 0)
            continue;                 /* !n with no such entry */

        if (changed > 0)
            printf("%s\n", expanded); /* show what !! turned into */

        history_add(expanded);

        parsed = parse_line(expanded, &pipeline);
        if (parsed == 0) {
            struct timespec started, finished;

            clock_gettime(CLOCK_MONOTONIC, &started);
            last_status = execute_pipeline(&pipeline);
            clock_gettime(CLOCK_MONOTONIC, &finished);

            /*
             * Timing goes to stderr so redirecting stdout never puts
             * the duration inside a file the command wrote.
             */
            fprintf(stderr, COLOR_TIME "[%.1f ms]" COLOR_RESET " ",
                    elapsed_ms(&started, &finished));
        } else if (parsed < 0) {
            last_status = 2;          /* syntax error, like bash */
        }
    }

    printf("\n");
    return 0;
}
