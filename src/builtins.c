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
 *
 * Author: Nihal (AI-assisted: yes — see docs/AI_USAGE_LOG.md)
 * OS concept: environment and working directory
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
        "  history -t      show history with timestamps\n"
        "  jobs            show background jobs\n"
        "  fg [%%n]        bring a stopped job to the foreground\n"
        "  bg [%%n]        resume a stopped job in the background\n"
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

/* ------------------------------------------------------------------ */
/* export                                                             */
/* ------------------------------------------------------------------ */

static int valid_var_name(const char *name)
{
    if (!isalpha((unsigned char)name[0]) && name[0] != '_')
        return 0;

    for (int i = 1; name[i]; i++) {
        if (!isalnum((unsigned char)name[i]) && name[i] != '_')
            return 0;
    }
    return 1;
}

static int builtin_export(Command *c)
{
    int status = 0;

    if (c->argc == 1) {
        for (char **env = environ; *env; env++)
            printf("%s\n", *env);
        return 0;
    }

    for (int i = 1; i < c->argc; i++) {
        char *arg = c->argv[i];
        char *eq = strchr(arg, '=');
        char name[128];

        if (!eq) {
            /* "export NAME" just reports the current value. */
            const char *value = getenv(arg);
            if (value)
                printf("%s=%s\n", arg, value);
            else
                fprintf(stderr, "mysh: export: %s: not set\n", arg);
            continue;
        }

        size_t len = (size_t)(eq - arg);
        if (len >= sizeof name) {
            fprintf(stderr, "mysh: export: name too long\n");
            status = 1;
            continue;
        }

        memcpy(name, arg, len);
        name[len] = '\0';

        if (!valid_var_name(name)) {
            fprintf(stderr, "mysh: export: '%s' is not a valid name\n", name);
            status = 1;
            continue;
        }
        if (setenv(name, eq + 1, 1) < 0) {
            perror("mysh: export");
            status = 1;
        }
    }

    return status;
}

/* ------------------------------------------------------------------ */
/* dispatch                                                           */
/* ------------------------------------------------------------------ */

int is_builtin(const char *name)
{
    static const char *names[] = {
        "cd", "pwd", "help", "exit", "history", "jobs", "export", "sysmon",
        "fg", "bg", NULL
    };

    for (int i = 0; names[i]; i++) {
        if (strcmp(name, names[i]) == 0)
            return 1;
    }
    return 0;
}

int run_builtin(Command *c)
{
    const char *name = c->argv[0];
    if (strcmp(name, "cd") == 0)
        return builtin_cd(c);
    if (strcmp(name, "pwd") == 0)
        return builtin_pwd();
    if (strcmp(name, "help") == 0)
        return builtin_help();
    if (strcmp(name, "exit") == 0)
        return builtin_exit(c);

    if (strcmp(name, "history") == 0) {
        if (c->argc > 1 && strcmp(c->argv[1], "-t") == 0)
            history_print_timed();
        else if (c->argc > 1)
            history_search(c->argv[1]);
        else
            history_print();
        return 0;
    }
    if (strcmp(name, "jobs") == 0) {
        jobs_reap();
        jobs_list();
        return 0;
    }
    if (strcmp(name, "export") == 0)
        return builtin_export(c);
    if (strcmp(name, "sysmon") == 0)
        return run_sysmon();
    if (strcmp(name, "fg") == 0)
        return jobs_fg(c->argc > 1 ? c->argv[1] : NULL);
    if (strcmp(name, "bg") == 0)
        return jobs_bg(c->argc > 1 ? c->argv[1] : NULL);

    fprintf(stderr, "mysh: %s: not a builtin\n", name);
    return 1;
}
