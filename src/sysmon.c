/*
 * sysmon.c - a live system report built from /proc.
 *
 * /proc is a virtual filesystem: the kernel generates its contents on
 * demand, so reading these files is really asking the kernel for current
 * statistics. sysmon reads:
 *
 *   /proc/uptime          seconds since boot
 *   /proc/loadavg         1, 5 and 15 minute load averages
 *   /proc/meminfo         MemTotal, MemFree, MemAvailable (kB)
 *   /proc/<pid>/stat      state, ppid, utime, stime, rss, command name
 *
 * The stat file is interesting because the command name is inside
 * parentheses and may itself contain spaces or parentheses. We therefore
 * find the LAST ')' and parse the fields after it.
 */
#include <ctype.h>
#include <dirent.h>

#include "sysmon.h"
#include "jobs.h"

/* The parts of /proc/<pid>/stat that the dashboard displays. */
typedef struct {
    char          name[64];
    char          state;
    int           ppid;
    unsigned long utime;
    unsigned long stime;
    long          rss;
} ProcInfo;

static void memory_line(const char *label, long kb)
{
    if (kb < 0)
        printf("%-16s: unknown\n", label);
    else
        printf("%-16s: %ld MB\n", label, kb / 1024);
}

/*
 * Read MemTotal, MemFree and MemAvailable. Each output starts at -1 so
 * a missing key is shown as "unknown" instead of a fake zero.
 */
static void read_memory(long *total, long *free_kb, long *avail)
{
    FILE *f = fopen("/proc/meminfo", "r");
    char line[256];

    *total = -1;
    *free_kb = -1;
    *avail = -1;
    if (!f)
        return;

    while (fgets(line, sizeof line, f)) {
        long value;

        if (sscanf(line, "MemTotal: %ld", &value) == 1)
            *total = value;
        else if (sscanf(line, "MemFree: %ld", &value) == 1)
            *free_kb = value;
        else if (sscanf(line, "MemAvailable: %ld", &value) == 1)
            *avail = value;
    }
    fclose(f);
}
