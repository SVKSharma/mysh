/*
 * jobs.c - background jobs, SIGCHLD, SIGINT and SIGTSTP.
 *
 * When a child exits it does not disappear completely: it stays in the
 * process table as a zombie until its parent calls wait(). A shell that
 * never reaps ends up with a table full of <defunct> processes. We
 * handle that from two places:
 *
 *   - the SIGCHLD handler reaps pids that belong to tracked jobs, so a
 *     job that finishes while the user is idle does not stay a zombie;
 *   - jobs_reap() sweeps with waitpid(-1, ..., WNOHANG) from the main
 *     loop, catching anything the handler did not know about.
 *
 * SIGINT (Ctrl+C) and SIGTSTP (Ctrl+Z) are ignored by the shell. The
 * terminal sends them to the whole foreground process group, so the
 * shell receives them too. executor.c resets both to the default in
 * every child before exec.
 *
 * Author: Showvik Sharma (AI-assisted: yes — see docs/AI_USAGE_LOG.md)
 * OS concept: signals, job control and reaping
 */
#include "jobs.h"

Job jobs[MAX_JOBS];

static int next_job_id = 1;

static int job_alive(const Job *job)
{
    for (int i = 0; i < job->npids; i++) {
        if (job->pids[i] > 0)
            return 1;
    }
    return 0;
}

static void clear_pid(Job *job, pid_t pid)
{
    for (int k = 0; k < job->npids; k++) {
        if (job->pids[k] != pid)
            continue;

        job->pids[k] = 0;
        if (!job_alive(job))
            job->state = JOB_DONE;
        return;
    }
}

/*
 * Record what happened to one pid of a job. A stopped process keeps its
 * pid; an exited process clears its slot.
 */
static void note_status(Job *job, pid_t pid, int status)
{
    if (WIFSTOPPED(status)) {
        job->state = JOB_STOPPED;
        return;
    }

    clear_pid(job, pid);
}

/* Look up the job that owns `pid`, or return NULL. */
static Job *job_with_pid(pid_t pid)
{
    for (int i = 0; i < MAX_JOBS; i++) {
        Job *job = &jobs[i];

        if (job->state == JOB_FREE || job->state == JOB_DONE)
            continue;

        for (int k = 0; k < job->npids; k++) {
            if (job->pids[k] == pid)
                return job;
        }
    }
    return NULL;
}

/* Reap one specific pid without blocking. */
static void poll_pid(Job *job, pid_t pid)
{
    int status;
    pid_t got;

    got = waitpid(pid, &status, WNOHANG | WUNTRACED);
    if (got == pid)
        note_status(job, pid, status);
    else if (got < 0 && errno == ECHILD)
        clear_pid(job, pid);
}

static void on_sigchld(int signo)
{
    int saved_errno = errno;

    (void)signo;

    /*
     * waitpid() is one of the few functions that is safe to call from a
     * signal handler. printf() is not, which is why this handler only
     * updates the table.
     */
    for (int i = 0; i < MAX_JOBS; i++) {
        Job *job = &jobs[i];

        if (job->state == JOB_FREE || job->state == JOB_DONE)
            continue;

        for (int k = 0; k < job->npids; k++) {
            if (job->pids[k] > 0)
                poll_pid(job, job->pids[k]);
        }
    }

    errno = saved_errno;
}

/* Install a handler, printing a message if the kernel refuses. */
static void install_handler(int signo, void (*handler)(int))
{
    struct sigaction sa;

    memset(&sa, 0, sizeof sa);
    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    /* SA_RESTART keeps a foreground waitpid from failing on SIGCHLD. */
    sa.sa_flags = (handler == SIG_IGN) ? 0 : SA_RESTART;

    if (sigaction(signo, &sa, NULL) < 0)
        perror("mysh: sigaction");
}

void jobs_init(void)
{
    memset(jobs, 0, sizeof jobs);

    install_handler(SIGCHLD, on_sigchld);
    install_handler(SIGINT, SIG_IGN);
    install_handler(SIGTSTP, SIG_IGN);
}

/*
 * Shared body of jobs_add() and jobs_add_stopped(): reserve a slot and
 * copy the pids that are still alive.
 */
static Job *claim_slot(pid_t *pids, int npids, const char *cmdline, int state)
{
    for (int i = 0; i < MAX_JOBS; i++) {
        Job *job = &jobs[i];
        int kept = 0;

        if (job->state != JOB_FREE)
            continue;

        job->id = next_job_id++;
        job->npids = 0;
        for (int k = 0; k < npids && k < MAX_STAGES; k++) {
            if (pids[k] <= 0)
                continue;
            job->pids[job->npids++] = pids[k];
            kept++;
        }
        if (kept == 0) {
            job->state = JOB_FREE;
            return NULL;
        }

        job->lead_pid = job->pids[0];
        job->state = state;
        for (int k = job->npids; k < MAX_STAGES; k++)
            job->pids[k] = 0;
        snprintf(job->cmdline, sizeof job->cmdline, "%s", cmdline);
        return job;
    }

    fprintf(stderr, "mysh: too many background jobs (limit %d)\n", MAX_JOBS);
    return NULL;
}

int jobs_add(pid_t *pids, int npids, const char *cmdline)
{
    Job *job = claim_slot(pids, npids, cmdline, JOB_RUNNING);

    if (!job)
        return -1;

    fprintf(stderr, "[%d] %d\n", job->id, (int)job->lead_pid);
    return job->id;
}

int jobs_add_stopped(pid_t *pids, int npids, const char *cmdline)
{
    Job *job = claim_slot(pids, npids, cmdline, JOB_STOPPED);

    if (!job)
        return -1;

    fprintf(stderr, "[%d] %d Stopped\n", job->id, (int)job->lead_pid);
    return job->id;
}

void jobs_reap(void)
{
    int status;
    pid_t pid;

    while ((pid = waitpid(-1, &status, WNOHANG | WUNTRACED)) > 0) {
        Job *job = job_with_pid(pid);

        if (job)
            note_status(job, pid, status);
    }
}

static const char *state_name(int state)
{
    if (state == JOB_RUNNING)
        return "Running";
    if (state == JOB_STOPPED)
        return "Stopped";
    return "Done";
}

void jobs_list(void)
{
    int shown = 0;

    for (int i = 0; i < MAX_JOBS; i++) {
        Job *job = &jobs[i];

        if (job->state == JOB_FREE)
            continue;

        shown = 1;

        printf("[%d] %-6d %-7s %s\n", job->id, (int)job->lead_pid,
               state_name(job->state), job->cmdline);

        /* Listing is also the cleanup point for finished jobs. */
        if (job->state == JOB_DONE)
            job->state = JOB_FREE;
    }

    if (!shown)
        printf("(no jobs)\n");
}

int jobs_running_count(void)
{
    int count = 0;

    for (int i = 0; i < MAX_JOBS; i++) {
        if (jobs[i].state == JOB_RUNNING || jobs[i].state == JOB_STOPPED)
            count++;
    }
    return count;
}

/* ------------------------------------------------------------------ */
/* fg and bg                                                          */
/* ------------------------------------------------------------------ */

/*
 * Find the job named on the command line.
 *
 * With an argument, match the job number that `jobs` prints. Without
 * one, pick the most recently created job that is still alive, which is
 * what a bare "fg" does in bash.
 */
static Job *find_job(const char *arg)
{
    Job *newest = NULL;

    if (arg) {
        char *end;
        long number;

        /* Accept the "2" of "fg 2" and also the "%2" that jobs prints. */
        if (*arg == '%')
            arg++;

        number = strtol(arg, &end, 10);
        if (*end != '\0' || number < 1) {
            fprintf(stderr, "mysh: %s: no such job\n", arg);
            return NULL;
        }

        for (int i = 0; i < MAX_JOBS; i++) {
            if (jobs[i].state != JOB_FREE && jobs[i].id == (int)number)
                return &jobs[i];
        }

        fprintf(stderr, "mysh: %s: no such job\n", arg);
        return NULL;
    }

    for (int i = 0; i < MAX_JOBS; i++) {
        Job *job = &jobs[i];

        if (job->state != JOB_RUNNING && job->state != JOB_STOPPED)
            continue;
        if (!newest || job->id > newest->id)
            newest = job;
    }

    if (!newest)
        fprintf(stderr, "mysh: no current job\n");
    return newest;
}

/* Send SIGCONT to every process in the job. */
static void resume_job(Job *job)
{
    for (int k = 0; k < job->npids; k++) {
        if (job->pids[k] > 0)
            kill(job->pids[k], SIGCONT);
    }
}

/* Turn a waitpid status into an exit code, the same way executor.c does. */
static int exit_code_of(int child_status)
{
    if (WIFEXITED(child_status))
        return WEXITSTATUS(child_status);
    if (WIFSIGNALED(child_status))
        return 128 + WTERMSIG(child_status);
    if (WIFSTOPPED(child_status))
        return 128 + WSTOPSIG(child_status);
    return 1;
}

int jobs_fg(const char *arg)
{
    Job *job = find_job(arg);
    int status = 0;

    if (!job)
        return 1;

    printf("%s\n", job->cmdline);

    resume_job(job);
    job->state = JOB_RUNNING;

    /*
     * Wait for the job's own pids rather than for any child, so a
     * background job finishing at the same moment is not mistaken for
     * this one.
     */
    for (int k = 0; k < job->npids; k++) {
        int child_status = 0;
        pid_t got;

        if (job->pids[k] <= 0)
            continue;

        do {
            got = waitpid(job->pids[k], &child_status, WUNTRACED);
        } while (got < 0 && errno == EINTR);

        if (got < 0) {
            clear_pid(job, job->pids[k]);
            continue;
        }

        if (WIFSTOPPED(child_status)) {
            /* Ctrl+Z again: the job stays stopped and stays in the table. */
            job->state = JOB_STOPPED;
            fprintf(stderr, "mysh: [%d] Stopped\n", job->id);
            continue;
        }

        status = exit_code_of(child_status);
        clear_pid(job, job->pids[k]);
    }

    return status;
}

int jobs_bg(const char *arg)
{
    Job *job = find_job(arg);

    if (!job)
        return 1;

    /*
     * A job that is already running needs nothing done to it: & put it
     * in the background in the first place.
     */
    if (job->state == JOB_RUNNING) {
        printf("[%d] already running\n", job->id);
        return 0;
    }

    resume_job(job);
    job->state = JOB_RUNNING;
    printf("[%d] %d\n", job->id, (int)job->lead_pid);
    return 0;
}
