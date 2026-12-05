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
 *
 * Author: Showvik Sharma (AI-assisted: yes — see docs/AI_USAGE_LOG.md)
 * OS concept: fork/exec, pipes, redirection and waiting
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

/*
 * Child side of fork(): connect the two pipe ends this stage needs,
 * apply file redirections, and close everything else.
 *
 * Files win over pipes, so "cmd > f | next" writes to f.
 */
static int setup_child(const Pipeline *p, int index, int pipes[][2])
{
    const Command *c = &p->cmds[index];
    int pipe_count = p->ncmds - 1;

    if (index > 0)
        dup2(pipes[index - 1][0], STDIN_FILENO);
    if (index < pipe_count)
        dup2(pipes[index][1], STDOUT_FILENO);

    if (c->has_infile && redirect_from(c->infile) < 0)
        return -1;
    if (c->has_outfile &&
        redirect_to(c->outfile, STDOUT_FILENO, c->append) < 0)
        return -1;

    if (p->background && index == 0 && !c->has_infile)
        redirect_stdin_from_null();

    /* Dropping the parent's copies is what lets the reader see EOF. */
    close_pipes(pipes, pipe_count);
    reset_child_signals();
    return 0;
}

/*
 * Run the stage in the child. A builtin is called here (not exec'd) so
 * its stdout is already the pipe or file.
 *
 * Every failure path leaves with exit(1), which is the status the
 * project specification asks for when the command cannot be run.
 */
static void run_child_stage(Pipeline *p, int index, int pipes[][2])
{
    Command *c = &p->cmds[index];

    if (setup_child(p, index, pipes) < 0)
        _exit(1);

    if (is_builtin(c->argv[0]))
        _exit(run_builtin(c));

    execvp(c->argv[0], c->argv);

    /* execvp only returns when it failed. */
    fprintf(stderr, "mysh: %s: %s\n", c->argv[0], strerror(errno));
    if (errno == ENOENT)
        fprintf(stderr, "mysh: %s: command not found\n", c->argv[0]);

    _exit(1);
}

/*
 * Fork one child per stage. Returns how many were started; a fork
 * failure ends the loop and the caller closes the remaining pipes.
 */
static int spawn_stages(Pipeline *p, int pipes[][2], pid_t *pids)
{
    int started = 0;

    for (int i = 0; i < p->ncmds; i++) {
        pid_t pid = fork();

        if (pid < 0) {
            perror("mysh: fork");
            break;
        }
        if (pid == 0)
            run_child_stage(p, i, pipes);

        pids[i] = pid;
        started++;
    }

    return started;
}

/* Turn one waitpid status into the exit code the shell reports. */
static int status_code(int child_status)
{
    if (WIFEXITED(child_status))
        return WEXITSTATUS(child_status);
    if (WIFSIGNALED(child_status))
        return 128 + WTERMSIG(child_status);
    if (WIFSTOPPED(child_status))
        return 128 + WSTOPSIG(child_status);
    return 1;
}

/*
 * Wait for every foreground stage. WUNTRACED makes waitpid return when
 * a child is stopped by Ctrl+Z, not only when it exits.
 *
 * A stopped pipeline is not left in limbo: it is registered with the
 * job table, so `jobs` lists it and `fg` or `bg` can bring it back.
 */
static int wait_foreground(Pipeline *p, pid_t *pids, int count)
{
    int status = 0;
    int stopped = 0;

    for (int i = 0; i < count; i++) {
        int child_status = 0;
        pid_t got;

        do {
            got = waitpid(pids[i], &child_status, WUNTRACED);
        } while (got < 0 && errno == EINTR);

        if (got < 0)
            continue;

        if (WIFSTOPPED(child_status)) {
            stopped = 1;
            continue;              /* keep the pid; the job is still alive */
        }

        status = status_code(child_status);
        pids[i] = 0;
    }

    if (stopped)
        jobs_add_stopped(pids, count, p->raw);

    return status;
}

int execute_pipeline(Pipeline *p)
{
    int pipes[MAX_STAGES][2];
    pid_t pids[MAX_STAGES];
    int started;

    /*
     * A single builtin without a pipe or '&' must run in the shell
     * itself: cd changes the shell's directory, export changes its
     * environment, exit must end the REPL. Forking them would affect
     * only the child.
     */
    if (p->ncmds == 1 && !p->background && is_builtin(p->cmds[0].argv[0]))
        return run_builtin(&p->cmds[0]);

    /* n commands need n-1 pipes: a | b | c uses two. */
    for (int i = 0; i < p->ncmds - 1; i++) {
        if (pipe(pipes[i]) < 0) {
            perror("mysh: pipe");
            return 1;
        }
    }

    started = spawn_stages(p, pipes, pids);

    /* The parent has no use for any pipe descriptor. */
    close_pipes(pipes, p->ncmds - 1);

    if (started == 0)
        return 1;

    if (p->background) {
        jobs_add(pids, started, p->raw);
        return 0;
    }

    return wait_foreground(p, pids, started);
}
