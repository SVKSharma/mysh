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

static int builtin_help(void)
{
    printf(
        "mysh - a small Unix-like shell\n"
        "\n"
        "Builtins:\n"
        "  cd [dir]        change directory (no argument goes to $HOME)\n"
        "  pwd             print the current directory\n"
        "  history [text]  show history, or search it for text\n"
        "  jobs            show background jobs\n"
        "  export [VAR=val] set a variable, or list the environment\n"
        "  sysmon          show shell, memory and child process info\n"
        "  help            show this text\n"
        "  exit [status]   leave the shell\n"
        "\n"
        "Operators:\n"
        "  cmd | cmd       send stdout of one command into the next\n"
        "  cmd > file      redirect stdout, overwrite the file\n"
        "  cmd >> file     redirect stdout, append to the file\n"
        "  cmd < file      redirect stdin from a file\n"
        "  cmd &           run the command in the background\n"
        "\n"
        "History:\n"
        "  !!              run the previous command\n"
        "  !n              run command number n from `history`\n"
        "  history text    search history for text\n"
        "\n"
        "Signals:\n"
        "  Ctrl+C          interrupt the foreground command\n"
        "  Ctrl+Z          stop the foreground command; mysh survives\n"
        "\n"
        "Examples:\n"
        "  ls -l | grep \".c\" | wc -l\n"
        "  echo hello > notes.txt\n"
        "  cat notes.txt | sort >> all.txt\n"
        "  sleep 5 &\n"
        "  sysmon\n");
    return 0;
}

static int builtin_exit(Command *c)
{
    int status = 0;

    if (c->argc > 1)
        status = atoi(c->argv[1]);
    exit(status);
}
