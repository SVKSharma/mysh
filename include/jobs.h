#ifndef JOBS_H
#define JOBS_H

#include "shell.h"

#define JOB_FREE    0
#define JOB_RUNNING 1
#define JOB_STOPPED 2
#define JOB_DONE    3

/*
 * A background job. A pipeline started with '&' is one job even though
 * it may contain several processes, so all of their pids are kept here.
 * A pid slot is cleared when that process is reaped.
 *
 * Author: Showvik Sharma (AI-assisted: no)
 * OS concept: job control and signals
 */
typedef struct {
    int   id;                    /* number shown by `jobs`, e.g. [2] */
    pid_t lead_pid;              /* first pid, kept for display */
    pid_t pids[MAX_STAGES];
    int   npids;
    int   state;
    char  cmdline[JOB_CMDLEN];
} Job;

extern Job jobs[MAX_JOBS];

/* Set up the job table, SIGCHLD handler, and SIGINT/SIGTSTP handling. */
void jobs_init(void);

/* Register a background pipeline. Returns the new job id, or -1. */
int  jobs_add(pid_t *pids, int npids, const char *cmdline);

/*
 * Register a foreground pipeline that Ctrl+Z just stopped, so `jobs`,
 * `fg` and `bg` can see it. Pid slots that are 0 are ignored. Returns
 * the new job id, or -1.
 */
int  jobs_add_stopped(pid_t *pids, int npids, const char *cmdline);

/* Reap children that have exited or stopped, without blocking. */
void jobs_reap(void);

/* Print the job table, clearing entries that are finished. */
void jobs_list(void);

/* Number of background jobs still alive (running or stopped). */
int  jobs_running_count(void);

/*
 * Move a job between the foreground and the background.
 *
 * `fg` resumes a stopped job, waits for it, and returns its status.
 * `bg` resumes a stopped job in place. Both take the job number that
 * `jobs` prints; with no argument they use the most recently created
 * job that is still alive.
 */
int jobs_fg(const char *arg);
int jobs_bg(const char *arg);

#endif /* JOBS_H */
