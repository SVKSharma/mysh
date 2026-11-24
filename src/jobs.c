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

int jobs_add(pid_t *pids, int npids, const char *cmdline)
{
    for (int i = 0; i < MAX_JOBS; i++) {
        Job *job = &jobs[i];

        if (job->state != JOB_FREE)
            continue;

        job->id = next_job_id++;
        job->lead_pid = pids[0];
        job->npids = npids;
        job->state = JOB_RUNNING;
        for (int k = 0; k < npids; k++)
            job->pids[k] = pids[k];
        for (int k = npids; k < MAX_STAGES; k++)
            job->pids[k] = 0;
        snprintf(job->cmdline, sizeof job->cmdline, "%s", cmdline);

        fprintf(stderr, "[%d] %d\n", job->id, (int)pids[0]);
        return job->id;
    }

    fprintf(stderr, "mysh: too many background jobs (limit %d)\n", MAX_JOBS);
    return -1;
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
