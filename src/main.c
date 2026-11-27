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
