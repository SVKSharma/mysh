/*
 * builtins.c - commands that run inside the shell process.
 *
 * A builtin is a command with no separate executable. It has access to
 * the shell's own state, which is the whole point for cd (chdir affects
 * the calling process), export (environment), exit, history and jobs.
 * pwd, help and sysmon do not strictly need it, but running them here
 * avoids a pointless fork.
 *
 * If a builtin appears inside a pipeline ("pwd | wc -l"), executor.c
 * runs it in the child instead, so its stdout goes into the pipe.
 */
#include <ctype.h>

#include "builtins.h"
#include "history.h"
#include "jobs.h"
#include "sysmon.h"

extern char **environ;

/* ------------------------------------------------------------------ */
/* cd, pwd, help, exit                                                */
/* ------------------------------------------------------------------ */

static int builtin_cd(Command *c)
{
    const char *dir;

    if (c->argc > 2) {
        fprintf(stderr, "mysh: cd: too many arguments\n");
        return 1;
    }

    dir = (c->argc == 2) ? c->argv[1] : getenv("HOME");
    if (!dir) {
        fprintf(stderr, "mysh: cd: HOME is not set\n");
        return 1;
    }
    if (chdir(dir) < 0) {
        fprintf(stderr, "mysh: cd: %s: %s\n", dir, strerror(errno));
        return 1;
    }
    return 0;
}

static int builtin_pwd(void)
{
    char cwd[PATH_MAX];

    if (!getcwd(cwd, sizeof cwd)) {
        perror("mysh: pwd");
        return 1;
    }
    printf("%s\n", cwd);
    return 0;
}
