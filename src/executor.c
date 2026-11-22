/*
 * executor.c - turn a parsed Pipeline into real processes.
 *
 * The pattern is always the same:
 *
 *   pipe()    kernel buffer connecting two processes
 *   fork()    duplicate the shell; the child becomes the command
 *   dup2()    point fd 0 / fd 1 at the right pipe end or file
 *   close()   drop every descriptor the child does not need, or EOF
 *             never arrives and the pipeline hangs
 *   execvp()  replace the child's memory image with the real program
 *   waitpid() the parent waits for foreground children
 *
 * All children are forked before the parent waits for any of them.
 * Waiting stage by stage would deadlock as soon as a pipeline moves
 * more data than the pipe buffer (about 64 KiB).
 */
#include "executor.h"
#include "builtins.h"
#include "jobs.h"

/* Open a file and make it fd 0 or 1. Returns -1 after printing an error. */
static int redirect_to(const char *path, int target, int append)
{
    int flags = O_WRONLY | O_CREAT | (append ? O_APPEND : O_TRUNC);
    int fd = open(path, flags, 0644);

    if (fd < 0) {
        fprintf(stderr, "mysh: %s: %s\n", path, strerror(errno));
        return -1;
    }
    if (dup2(fd, target) < 0) {
        fprintf(stderr, "mysh: dup2: %s\n", strerror(errno));
        close(fd);
        return -1;
    }
    close(fd);
    return 0;
}

static int redirect_from(const char *path)
{
    int fd = open(path, O_RDONLY);

    if (fd < 0) {
        fprintf(stderr, "mysh: %s: %s\n", path, strerror(errno));
        return -1;
    }
    if (dup2(fd, STDIN_FILENO) < 0) {
        fprintf(stderr, "mysh: dup2: %s\n", strerror(errno));
        close(fd);
        return -1;
    }
    close(fd);
    return 0;
}

/* Point fd 0 at /dev/null so a background job cannot steal the keyboard. */
static void redirect_stdin_from_null(void)
{
    int fd = open("/dev/null", O_RDONLY);

    if (fd < 0)
        return;
    dup2(fd, STDIN_FILENO);
    close(fd);
}

/* Close every pipe descriptor. Each end is used exactly once. */
static void close_pipes(int pipes[][2], int count)
{
    for (int i = 0; i < count; i++) {
        close(pipes[i][0]);
        close(pipes[i][1]);
    }
}

/*
 * The shell ignores SIGINT and SIGTSTP; ignored signals survive exec.
 * Reset them so Ctrl+C can interrupt the new program and Ctrl+Z can stop
 * it. SIGCHLD is reset too because the child does not run our handler.
 */
static void reset_child_signals(void)
{
    signal(SIGINT, SIG_DFL);
    signal(SIGTSTP, SIG_DFL);
    signal(SIGCHLD, SIG_DFL);
}
