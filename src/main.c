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
 */
#include "executor.h"
#include "history.h"
#include "jobs.h"
#include "parser.h"

int last_status = 0;

static void print_prompt(void)
{
    char cwd[PATH_MAX];

    if (getcwd(cwd, sizeof cwd))
        printf("mysh:%s$ ", cwd);
    else
        printf("mysh$ ");
    fflush(stdout);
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
        if (parsed == 0)
            last_status = execute_pipeline(&pipeline);
        else if (parsed < 0)
            last_status = 2;          /* syntax error, like bash */
    }

    printf("\n");
    return 0;
}
