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
