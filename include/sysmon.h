#ifndef SYSMON_H
#define SYSMON_H

/*
 * Print a live system report by reading the Linux /proc filesystem:
 * uptime, load average, memory, background jobs, and this shell's
 * child processes.
 */
int run_sysmon(void);

#endif /* SYSMON_H */
