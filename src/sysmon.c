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

/*
 * Parse one stat line. `buf` must be writable because strtok() writes
 * NUL bytes into it. After the last ')' the fields are:
 *   3 = state, 4 = ppid, 14 = utime, 15 = stime, 24 = rss.
 */
static int parse_stat(char *buf, ProcInfo *info)
{
    char *open = strchr(buf, '(');
    char *close = strrchr(buf, ')');
    char *tok;
    size_t len;
    int field;

    if (!open || !close || close <= open)
        return -1;

    len = (size_t)(close - open - 1);
    if (len >= sizeof info->name)
        len = sizeof info->name - 1;
    memcpy(info->name, open + 1, len);
    info->name[len] = '\0';

    info->state = '?';
    info->ppid = -1;
    info->utime = 0;
    info->stime = 0;
    info->rss = 0;

    tok = strtok(close + 1, " ");
    field = 3;
    while (tok) {
        switch (field) {
        case 3:
            info->state = tok[0];
            break;
        case 4:
            info->ppid = atoi(tok);
            break;
        case 14:
            info->utime = strtoul(tok, NULL, 10);
            break;
        case 15:
            info->stime = strtoul(tok, NULL, 10);
            break;
        case 24:
            info->rss = strtol(tok, NULL, 10);
            break;
        default:
            break;
        }
        tok = strtok(NULL, " ");
        field++;
    }
    return 0;
}

/* Read and parse /proc/<pid_text>/stat. */
static int read_proc_stat(const char *pid_text, ProcInfo *info)
{
    char path[300];
    char buf[1024];
    FILE *f;
    int ok;

    snprintf(path, sizeof path, "/proc/%s/stat", pid_text);
    f = fopen(path, "r");
    if (!f)
        return -1;
    if (!fgets(buf, sizeof buf, f)) {
        fclose(f);
        return -1;
    }
    fclose(f);

    ok = parse_stat(buf, info);
    return ok;
}

/* Print one row of the child table. */
static void print_child_row(const char *pid_text, const ProcInfo *info)
{
    double cpu = (double)(info->utime + info->stime) /
                 (double)sysconf(_SC_CLK_TCK);
    double rss_mb = (double)info->rss * (double)sysconf(_SC_PAGESIZE) /
                    (1024.0 * 1024.0);

    if (rss_mb < 0.0)
        rss_mb = 0.0;

    printf("%-7s %-6c %-8.2f %-8.1f %s\n",
           pid_text, info->state, cpu, rss_mb, info->name);
}

/*
 * Walk /proc and print the processes whose parent is this shell.
 * A process can exit between readdir and fopen; that is normal, so a
 * failed read is simply skipped.
 */
static void print_children(pid_t self)
{
    DIR *proc = opendir("/proc");
    struct dirent *entry;
    int found = 0;

    if (!proc) {
        perror("mysh: sysmon: /proc");
        return;
    }

    printf("\n%-7s %-6s %-8s %-8s %s\n",
           "PID", "STATE", "CPU(s)", "RSS(MB)", "COMMAND");

    while ((entry = readdir(proc)) != NULL) {
        ProcInfo info;

        if (!isdigit((unsigned char)entry->d_name[0]))
            continue;
        if (read_proc_stat(entry->d_name, &info) < 0)
            continue;
        if (info.ppid != (int)self)
            continue;

        print_child_row(entry->d_name, &info);
        found = 1;
    }

    closedir(proc);

    if (!found)
        printf("  (none)\n");
}

int run_sysmon(void)
{
    long total, free_kb, avail;
    double up = 0.0, load1 = 0.0, load5 = 0.0, load15 = 0.0;
    FILE *f;
    pid_t self = getpid();

    jobs_reap();                      /* count jobs accurately */

    f = fopen("/proc/uptime", "r");
    if (f) {
        if (fscanf(f, "%lf", &up) != 1)
            up = 0.0;
        fclose(f);
    }

    f = fopen("/proc/loadavg", "r");
    if (f) {
        if (fscanf(f, "%lf %lf %lf", &load1, &load5, &load15) != 3)
            load1 = load5 = load15 = 0.0;
        fclose(f);
    }

    read_memory(&total, &free_kb, &avail);

    {
        long seconds = (long)up;

        printf("mysh pid        : %d\n", (int)self);
        printf("parent pid      : %d\n", (int)getppid());
        printf("uptime          : %ldh %ldm %lds\n",
               seconds / 3600, (seconds % 3600) / 60, seconds % 60);
    }

    printf("load average    : %.2f %.2f %.2f\n", load1, load5, load15);
    memory_line("memory total", total);
    memory_line("memory free", free_kb);
    memory_line("memory available", avail);
    printf("background jobs : %d\n", jobs_running_count());

    print_children(self);
    return 0;
}
