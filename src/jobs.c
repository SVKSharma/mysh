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
