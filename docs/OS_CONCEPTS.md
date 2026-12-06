# OS Concepts

This file is the theory behind `mysh`, written around the parts of the code we can
point to during the viva. It is not a copy of the textbook. Each section answers
the same six questions, and then the question we expect to be asked.

The short version: a shell is a loop that reads a line, starts processes, connects
them with pipes, waits for them, and keeps enough state to do it again. Almost
every operating-system idea in the course shows up somewhere in that loop.

## Concept map

| # | Concept | Main system calls | Where it lives |
|---|---|---|---|
| 1 | Process creation and program loading | `fork`, `execvp` | `src/executor.c` |
| 2 | Termination, zombies, orphans, reaping | `waitpid`, `SIGCHLD` | `src/executor.c`, `src/jobs.c` |
| 3 | File descriptors and redirection | `open`, `dup2`, `close` | `src/executor.c` |
| 4 | Inter-process communication with pipes | `pipe`, `dup2` | `src/executor.c` |
| 5 | Signals | `sigaction`, `kill` | `src/jobs.c`, `src/executor.c` |
| 6 | Job control and process groups | `kill`, `waitpid` | `src/jobs.c` |
| 7 | Environment and working directory | `chdir`, `getcwd`, `setenv`, `getenv` | `src/builtins.c`, `src/parser.c` |
| 8 | The `/proc` virtual filesystem | `fopen`, `readdir` on `/proc` | `src/sysmon.c` |
| 9 | Persistent state | `fopen`, `fprintf`, `time` | `src/history.c` |

---

## 1. Process creation and program loading (`fork`, `exec`)

**Definition.** A process is a program that is currently running. It has its own
address space, its own file-descriptor table, a process id (pid), and a parent.
`fork()` makes a copy of the calling process; `execvp()` replaces the copy's
memory image with another program.

**Why the OS needs it.** The shell has to run other programs without turning into
them. If the shell loaded `ls` into its own memory, the shell would be gone after
`ls` finished. The fork/exec pair solves that: the parent keeps the shell, the
child becomes the command. It also gives the OS a clean boundary. A crash in the
child does not take the parent down, and the kernel can apply different
permissions and limits to each process.

**Algorithm / steps.**

1. The shell parses the line into a `Pipeline`.
2. For each stage, it calls `fork()`.
3. In the child, it sets up file descriptors (pipes, redirection), resets signal
   handlers, and calls `execvp()`.
4. In the parent, it saves the child's pid and either waits for it or puts it in
   the job table.
5. If `execvp()` returns, it failed; the child prints the error and exits with
   status 1.

**Example.** `sleep 30 &` forks one child. The child calls `execvp("sleep", ...)`
and becomes `sleep`. The parent prints the job number and returns to the prompt.
`ls -l | wc -l` forks two children; each one execs a different program.

**How `mysh` models it.** `spawn_stages()` in `src/executor.c` is the fork loop.
`run_child_stage()` runs in the child: `setup_child()` wires the descriptors,
then either `run_builtin()` or `execvp()` runs. A lone builtin such as `cd` is
handled earlier by `execute_pipeline()` and never forks, because it has to change
the shell itself. The parent stores the pids in a local array and passes them to
`wait_foreground()` or `jobs_add()`.

**Real Linux example.** Every process except the first one is created this way.
`systemd` (pid 1) forks and execs login shells, services, and everything else.
`fork()` is implemented on top of the `clone()` system call; `execve()` is the
actual system call behind `execvp()`. Running `strace -f -e trace=process ./mysh`
shows the fork/exec pairs as you type commands.

**Viva check.** What does `fork()` return in the parent and in the child, and why
does the child call `execvp()` immediately?

**Answer.** `fork()` returns 0 in the child, the child's pid in the parent, and
-1 on failure. The child calls `execvp()` immediately because it is a copy of the
shell, not a new program. If it returned to the REPL, there would be two shells
reading the same terminal. `execvp()` replaces the copy with the command, so only
the parent keeps running the shell loop. If `execvp()` fails, the child prints
the error and calls `_exit(1)`; the parent sees exit status 1 through `$?`.

---

## 2. Process termination, zombies, orphans and reaping (`waitpid`, `SIGCHLD`)

**Definition.** When a process exits, the kernel keeps a small entry for it until
the parent collects its exit status with `wait()` or `waitpid()`. That entry is a
zombie: no memory, no open files, just a pid and a status. An orphan is different:
it is a process whose parent died first. The kernel reparents orphans to `init`
(or to a subreaper), which reaps them.

**Why the OS needs it.** The parent needs the exit status to know whether the
command worked, and the kernel needs a place to keep that status until the parent
asks. If nobody reaps, the process table fills with `<defunct>` entries and pids
are wasted. On a long-running shell that is a real leak, not a cosmetic warning.

**Algorithm / steps.**

1. A child exits or stops; the kernel marks it and sends `SIGCHLD` to the parent.
2. The parent calls `waitpid(pid, &status, options)`.
3. `WIFEXITED(status)` means a normal exit; `WEXITSTATUS(status)` is the code.
4. `WIFSIGNALED(status)` means it was killed; the shell reports `128 + signal`
   (so Ctrl+C gives 130).
5. `WIFSTOPPED(status)` means it was stopped (Ctrl+Z); the pid stays alive.
6. The shell repeats until every child is collected.

**Example.** `false` exits 1, so `echo $?` prints 1. `sleep 30`, then Ctrl+C,
gives 130. Five `sleep 0.1 &` commands followed by `ps --ppid <shell-pid>` show
no `Z` entries, because the shell has already reaped them.

**How `mysh` models it.** There are two reaping paths, on purpose:

- `wait_foreground()` in `src/executor.c` waits for the exact pids of the
  foreground pipeline with `WUNTRACED`. If a child stopped, it keeps that pid
  and, after the loop, calls `jobs_add_stopped()` so the job is not lost.
- `on_sigchld()` in `src/jobs.c` runs when a child changes state. It only calls
  `waitpid(pid, ..., WNOHANG | WUNTRACED)` for pids that belong to tracked jobs,
  and updates the job table. `jobs_reap()` also sweeps with
  `waitpid(-1, ..., WNOHANG | WUNTRACED)` from the main loop before every prompt.
  The sweep catches children the job table does not know about.

`status_code()` and `exit_code_of()` turn a wait status into the number the shell
stores in `last_status`. `src/main.c` prints that value when the user types `$?`.

**Real Linux example.** `init`/`systemd` is the universal reaper for orphans.
`ps -o pid,ppid,stat,cmd` shows `Z` for a zombie and `T` for a stopped process.
`waitid()` is the more modern interface, but the idea is the same. The default
action for `SIGCHLD` is "ignore", but that does not stop zombies; the kernel still
keeps the entry until the parent waits, unless the parent sets `SA_NOCLDWAIT`.

**Viva check.** What is the difference between a zombie and an orphan, and why
does `mysh` reap in two places?

**Answer.** A zombie has exited but its parent has not waited for it; it is dead
but still in the table. An orphan is still alive but its parent is gone; it gets
reparented to init. We reap in two places because the `SIGCHLD` handler can only
safely touch the job table and call `waitpid`; it does not know about a child that
was never registered as a job. The main-loop sweep with `waitpid(-1, ...)` catches
anything left over. Foreground commands are waited for directly, because the shell
needs their status before it prints the next prompt.

---

## 3. File descriptors and redirection (`open`, `dup2`, `close`)

**Definition.** A file descriptor is a small integer that indexes the process's
open-file table. By convention 0 is stdin, 1 is stdout, and 2 is stderr. `open()`
returns the lowest free descriptor; `dup2(old, new)` makes `new` refer to the same
open file description as `old`, closing whatever `new` used to be.

**Why the OS needs it.** Programs should not need to know whether their output is
a terminal, a file, or a pipe. They just write to descriptor 1. The shell changes
what descriptor 1 points at before `exec`, and the program is none the wiser. This
is also a safety boundary: a process can only touch descriptors it owns.

**Algorithm / steps.**

1. `open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644)` for `>`, or `O_APPEND` for `>>`.
2. `dup2(fd, 1)` closes the old stdout and points 1 at the file.
3. `close(fd)` drops the extra reference, leaving only descriptor 1.
4. `execvp()` inherits descriptor 1, so the program writes to the file.
5. For `<`, `open(path, O_RDONLY)` and `dup2(fd, 0)`.

**Example.** `echo hello > notes.txt` opens or truncates `notes.txt`, points stdout
at it, and runs `echo`. `echo more >> notes.txt` uses `O_APPEND` so the old text
stays. `cat < notes.txt` points stdin at the file. `cmd > f | next` writes to `f`,
not into the pipe, because the file redirection is applied after the pipe wiring.

**How `mysh` models it.** `redirect_to()` and `redirect_from()` in
`src/executor.c` do the `open`/`dup2`/`close` sequence and print a clear error if
anything fails. `setup_child()` applies the pipe connections first, then the file
redirections, so a file wins over a pipe. The parent never touches its own
descriptors, which is why the shell's output keeps working after the child exits.

**Real Linux example.** The VFS turns an `open()` into a reference to an inode and
an open file description. `/proc/self/fd/` lists the current process's descriptors
as symlinks, which is a quick way to see what a process has open. `O_CLOEXEC` is
the modern way to stop a descriptor leaking across `exec`; `mysh` closes its pipe
descriptors by hand instead.

**Viva check.** Why does redirection happen in the child, and what does
`dup2(fd, 1)` do to the old descriptor 1?

**Answer.** Descriptors are per-process state. If the shell called `dup2` on
itself, its own stdout would stay pointed at the file after the command finished,
and the next prompt would be written into the file. Doing it in the child means
the change disappears when the child exits. `dup2(fd, 1)` first closes the current
descriptor 1, then makes 1 a copy of `fd`; both numbers now refer to the same open
file description. The following `close(fd)` removes the duplicate number, so only
descriptor 1 remains open. `exec` preserves it.

---

## 4. Inter-process communication with pipes (`pipe`, `dup2`)

**Definition.** A pipe is a one-way byte stream held in a kernel buffer. `pipe()`
returns two descriptors: one for reading and one for writing. Data written at one
end comes out at the other in order. A pipeline connects the stdout of one command
to the stdin of the next.

**Why the OS needs it.** Pipes let small programs cooperate without temporary
files and without knowing about each other. They also make streaming possible:
`grep` can start printing before `ls` has finished. The kernel owns the buffer, so
the processes do not need shared memory or a network connection.

**Algorithm / steps.**

1. For `n` commands, create `n - 1` pipes.
2. Fork all `n` children before waiting for any of them.
3. Child `i` reads from pipe `i - 1` (if it is not the first) and writes to pipe
   `i` (if it is not the last).
4. Every child closes every pipe descriptor it does not need.
5. The parent closes all pipe descriptors after forking.
6. The parent waits for the children.

**Example.** `seq 1 200000 | wc -l` moves far more data than the pipe buffer holds.
It works because all stages are forked before the parent waits. If the shell
waited for `seq` to finish before starting `wc`, `seq` would block when the buffer
filled, and the shell would wait forever. `yes | head -n 3` is the other direction:
the reader exits early, the writer gets `SIGPIPE` and dies.

**How `mysh` models it.** `execute_pipeline()` creates the pipes and calls
`spawn_stages()` to fork every stage. `setup_child()` calls `dup2()` for the two
ends each stage needs. `close_pipes()` closes every pipe descriptor in the child
and again in the parent. The child closes the parent's copies because a reader
only sees EOF when every write end is gone.

**Real Linux example.** Linux pipe buffers are 16 pages by default (64 KiB on a
4 KiB-page machine). `fcntl(fd, F_GETPIPE_SZ)` reads the size and `F_SETPIPE_SZ`
changes it. `splice()` can move data between a pipe and a file without copying it
through user space. Every shell's `|` is built on this.

**Viva check.** Why do `n` commands need `n - 1` pipes, and why must every unused
end be closed?

**Answer.** Each pipe connects one writer to one reader, so a chain of `n`
commands needs `n - 1` links. A reader sees EOF only when all write ends of its
pipe are closed. That includes the parent's copy and the copies held by every
other child. If one process keeps an unused write end open, the reader waits
forever even after the real writer exits. That is why `close_pipes()` runs in both
the child and the parent.

---

## 5. Signals (`SIGINT`, `SIGTSTP`, `SIGCHLD`, `SIGCONT`)

**Definition.** A signal is an asynchronous notification sent to a process. The
kernel, the terminal driver, or another process can send one. A process chooses
what happens with `sigaction`: run a handler, ignore it, or take the default
action (usually terminate, stop, or ignore).

**Why the OS needs it.** Signals let the user interrupt a running program, let the
terminal stop and resume jobs, and let a parent learn that a child changed state.
Without them, a stuck program could not be interrupted from the keyboard, and the
shell would have to poll constantly to notice exits.

**Algorithm / steps.**

1. `sigaction()` installs a handler or `SIG_IGN` for each signal.
2. The terminal driver sends `SIGINT` on Ctrl+C and `SIGTSTP` on Ctrl+Z to the
   foreground process group.
3. The kernel delivers the signal when the process next returns to user mode.
4. A handler runs; it should do as little as possible.
5. `SIGCHLD` tells the shell to reap; `SIGCONT` resumes a stopped job.

**Example.** `sleep 30` then Ctrl+C: `sleep` dies with `SIGINT`, the shell stays
alive, and the next prompt appears. Ctrl+Z: `sleep` stops, `jobs` shows it as
`Stopped`, `bg` resumes it in the background, `fg` brings it back. `kill -INT
<pid>` does the same thing from another terminal.

**How `mysh` models it.** `jobs_init()` in `src/jobs.c` installs `on_sigchld` for
`SIGCHLD` and `SIG_IGN` for `SIGINT` and `SIGTSTP`. `reset_child_signals()` in
`src/executor.c` puts all three back to `SIG_DFL` in the child before `exec`,
because ignored dispositions survive `exec`. `jobs_fg()` and `jobs_bg()` send
`SIGCONT` with `kill()` to every live pid in the job.

The handler is deliberately small. It saves `errno`, walks the job table, calls
`waitpid(pid, ..., WNOHANG | WUNTRACED)`, updates the state, and restores `errno`.
It does not call `printf`, `malloc`, or anything else that is not
async-signal-safe. The main loop does the printing.

**Real Linux example.** `kill -l` lists the signal numbers. `/proc/<pid>/status`
shows `SigIgn` and `SigCgt` masks for a process, which is a good way to prove that
the shell ignores Ctrl+C while its child does not. `SIGCHLD`, `SIGTSTP`, and
`SIGCONT` are the backbone of job control in every Unix shell.

**Viva check.** Why does the shell ignore `SIGINT` and `SIGTSTP`, and why does the
child reset them before `exec`?

**Answer.** The terminal sends Ctrl+C and Ctrl+Z to the whole foreground process
group. `mysh` does not create a new group, so the shell is in that group too. If
the shell took the default action, Ctrl+C would kill the shell along with the
command, and Ctrl+Z would stop it. Ignoring both keeps the shell alive. Ignored
signals are inherited across `exec`, so each child resets them to `SIG_DFL`;
otherwise Ctrl+C would not interrupt the program the user started.

---

## 6. Job control and process groups

**Definition.** A job is one pipeline, even if it contains several processes. A
process group is a set of processes that receive terminal signals together. A
session groups process groups and has at most one controlling terminal. The
terminal has one foreground process group; only that group reads input and gets
Ctrl+C/Ctrl+Z.

**Why the OS needs it.** The terminal has to know which job is allowed to read
from the keyboard and which job should receive the interrupt. Without groups, a
background job and the shell would fight over input, and Ctrl+C would have no
clear target.

**Algorithm / steps (full job control).**

1. The shell puts each new job in its own process group with `setpgid()`.
2. It gives the terminal to that group with `tcsetpgrp()`.
3. When the job stops or exits, the shell takes the terminal back.
4. `fg` gives the terminal to the job and waits; `bg` resumes it without the
   terminal.

**What `mysh` does instead.** We skip `setpgid()` and `tcsetpgrp()`. All children
stay in the shell's process group. The shell ignores Ctrl+C and Ctrl+Z, children
take the default action, and `fg`/`bg` send `SIGCONT` to the exact pids we stored.
Because the job never left the shell's group, the terminal already treats it as
part of the foreground group, so resuming it is enough for the demo.

This is a deliberate trade-off. It keeps the code small and easy to explain, but
it has a real cost: a Ctrl+C or Ctrl+Z sent by the terminal can reach background
jobs too, since they share the group. A background job that reads the terminal can
also compete with the shell for input. Full job control would fix both, at the
price of more code and more failure modes.

**Example.** `sleep 100`, Ctrl+Z, `jobs` → `Stopped sleep 100`, `bg` → running in
the background, `fg` → back in the foreground, Ctrl+C → status 130. `jobs` also
shows a finished background job once as `Done`, then removes it.

**How `mysh` models it.** `src/jobs.c` keeps a fixed table of `Job` structures.
Each `Job` has an id, a lead pid for display, every pid in the pipeline, a state,
and the command text. `jobs_add()` registers a background pipeline;
`jobs_add_stopped()` registers one that Ctrl+Z stopped. `find_job()` accepts `2`
or `%2`, and with no argument picks the newest live job. `jobs_fg()` waits on the
job's own pids, not on any child, so a different background job finishing at the
same moment is not mistaken for this one. `jobs_bg()` sends `SIGCONT` and marks
the job running.

**Real Linux example.** `ps -o pid,pgid,sid,tpgid,cmd` shows the process group,
session, and terminal group. Bash uses `setpgid()` and `tcsetpgrp()` for every
job. `setsid()` starts a new session with no controlling terminal, which is what
daemons do.

**Viva check.** Why does `mysh` not call `setpgid()`/`tcsetpgrp()`, and what does
that cost?

**Answer.** We wanted the job-control code to stay small enough to explain line by
line. Without a separate group and terminal handoff, all children stay in the
shell's group, so terminal signals can hit background jobs as well as the
foreground one, and a background job that reads stdin can steal input. The benefit
is that `fg` and `bg` are simple: keep the pids, send `SIGCONT`, and wait on those
pids. A production shell would do the full handoff.

---

## 7. Environment and the working directory (`chdir`, `getcwd`, `setenv`, `getenv`)

**Definition.** The environment is an array of `NAME=value` strings that is passed
to every program at `exec` time. The working directory is per-process kernel
state: relative paths are resolved against it, and a child inherits it from its
parent. `chdir()` changes it, `getcwd()` reads it, `setenv()` changes the
environment, and `getenv()` reads a variable.

**Why the OS needs it.** The environment carries configuration such as `PATH`,
`HOME`, and `LANG` without hard-coding it into every program. The working
directory gives relative paths a meaning and lets a user move around the file
system. Both are inherited, which is why a child sees the same `PATH` and the same
current directory as the shell that started it.

**Algorithm / steps.**

1. `cd` calls `chdir()` in the shell process.
2. `pwd` calls `getcwd()` and prints the result.
3. `export NAME=value` validates the name and calls `setenv(name, value, 1)`.
4. The parser expands `$NAME`, `${NAME}`, `$?`, and a leading `~` while it builds
   the command.
5. The next `fork` + `exec` gives the child the updated environment and the
   current directory.

**Example.** `cd /tmp` changes the prompt to `/tmp`. `cd` with no argument goes to
`$HOME`. `export GREETING=hello`, then `echo "$GREETING world"` prints
`hello world`. `export 1BAD=x` is rejected because a name cannot start with a
digit. `echo $?` prints the status of the previous command.

**How `mysh` models it.** `builtin_cd()`, `builtin_pwd()`, and `builtin_export()`
in `src/builtins.c` do the real work. `expand_variable()` in `src/parser.c` reads
the environment with `getenv()` and reads `last_status` for `$?`. A leading `~`
is expanded only at the start of a word, and only to `$HOME` (we do not support
`~user`). `export` with no argument walks the `environ` array and prints every
entry.

**Real Linux example.** The login process builds the first environment (with help
from PAM), and every child inherits it. `env`, `printenv`, and `export -p` show
it. `/proc/<pid>/environ` shows a process's environment, and `/proc/<pid>/cwd` is
a symlink to its working directory. `env -i` starts a program with an empty
environment, which is a quick way to prove inheritance matters.

**Viva check.** Why must `cd` and `export` be builtins?

**Answer.** Because both change state that belongs to the calling process. If `cd`
ran in a forked child, the child would change directory and then exit; the shell's
own working directory would be unchanged, so the next prompt would still show the
old path. `export` is the same: a child's environment dies with the child, so the
shell has to call `setenv()` itself for later commands to inherit the value.
`exit` is a builtin for the obvious reason: it has to end the shell, not a child.

---

## 8. The `/proc` virtual filesystem and CPU usage

**Definition.** `/proc` is a virtual filesystem. Its files are generated by the
kernel when they are read; they are not stored on disk. Each process has a
directory named after its pid, and files such as `/proc/<pid>/stat` describe it.
`/proc/stat`, `/proc/meminfo`, `/proc/loadavg`, and `/proc/uptime` describe the
whole system. `/proc/self` is a shortcut for the reading process.

**Why the OS needs it.** It gives user-space tools a stable, text-based way to ask
the kernel for live information without a special system call for every statistic.
`ps`, `top`, `free`, `uptime`, and `vmstat` all read `/proc` (or the underlying
kernel interfaces). It is also easy to debug: `cat /proc/stat` is often enough to
understand what a tool is doing.

**Algorithm / steps.**

1. Read `/proc/uptime` for seconds since boot.
2. Read `/proc/loadavg` for the 1, 5, and 15 minute load averages.
3. Read `/proc/meminfo` for `MemTotal`, `MemFree`, and `MemAvailable`.
4. Read the first `cpu ` line of `/proc/stat` twice, 200 ms apart, and compare the
   totals.
5. Walk `/proc` with `opendir`/`readdir`; for each numeric name, read
   `/proc/<pid>/stat` and keep the entries whose parent is this shell.
6. Print the report.

**Example.** `sysmon` prints something like:

```text
mysh pid        : 62717
parent pid      : 62227
uptime          : 49h 7m 52s
load average    : 1.21 1.14 1.06
cpu usage       : 12.4 % (37 of 295 ticks busy)
memory total    : 15750 MB
memory free     : 1474 MB
memory available: 7989 MB
background jobs : 1

PID     STATE  CPU(s)   RSS(MB)  COMMAND
62720   S      0.00     2.1      sleep
```

**How `mysh` models it.** `src/sysmon.c` contains one small reader per file.
`read_memory()` scans `meminfo`; `read_cpu_ticks()` reads the first `cpu` line;
`print_cpu()` takes the two samples and computes the busy share; `parse_stat()`
parses `/proc/<pid>/stat`; `print_children()` walks `/proc` and prints direct
children of the shell. `run_sysmon()` puts the report together and calls
`jobs_reap()` first so the background-job count is accurate.

The two details that caused real bugs:

- The command name in `/proc/<pid>/stat` is inside parentheses and can contain
  spaces or parentheses. We find the **last** `)` with `strrchr()` and parse the
  fields after it. Searching for the first `)` would break on names like
  `(foo) bar`.
- CPU counters are cumulative, so a single sample cannot give a percentage. We
  take two samples and guard `total2 - total1 <= 0`. Without that guard, two
  samples in the same tick divide by zero and print `nan`; that was one of our
  real bugs.

The `guest` and `guest_nice` fields are already included in `user` and `nice`, so
we sum only the first eight fields (`user` through `steal`). Adding the last two
would count that CPU time twice.

**Real Linux example.** `/proc/stat` is generated by the kernel's `show_stat()`
code. `top`, `htop`, `vmstat`, and `ps` read the same counters. On systems without
`/proc` (for example some BSDs), the shell still runs, but `sysmon` reports that
the files are missing.

**Viva check.** Why are `/proc` files not on disk, why does CPU percentage need
two samples, and why are `guest`/`guest_nice` left out of the total?

**Answer.** `/proc` is a kernel interface disguised as a filesystem; the kernel
builds the contents when a process reads them, so there is nothing to store.
`/proc/stat` gives totals since boot, not a current percentage; the only way to
know how busy the CPU is now is to compare two readings over an interval. `guest`
time is already counted inside `user`, and `guest_nice` inside `nice`, so adding
them separately would count the same ticks twice.

---

## 9. Persistent state (history file)

**Definition.** Persistent state is data that survives the process that created
it. `mysh` keeps command history in a file, `~/.mysh_history`, so the next shell
can load it. Each line is `<epoch seconds>` + a tab + the command.

**Why the OS needs it.** A process's memory disappears when it exits. Files are
the simplest way to keep state across runs. For a shell, history is a convenience
for the user and a useful log for debugging: you can see what was run and when,
even after a crash. Writing the file after every command, instead of only at
exit, means a crash does not lose the session.

**Algorithm / steps.**

1. On startup, open the file and read it line by line.
2. If a line starts with a digit and contains a tab, skip to after the tab; the
   rest is the command.
3. Store the command in a fixed in-memory array of 100 entries.
4. When a new command is accepted, suppress consecutive duplicates, drop the
   oldest entry if the array is full, and append the command to the array.
5. Append `<time>\t<command>` to the file immediately.
6. `!!` and `!n` are expanded before parsing; `history`, `history -t`, and
   `history <text>` read the memory or the file.

**Example.** `history` prints a numbered list. `history -t` prints the file with
readable timestamps. `!!` repeats the previous command and prints the expanded
line. `!2` repeats entry 2; `!999` prints `event not found` and does not run
anything. `grep`-style substring search is `history make`.

**How `mysh` models it.** `src/history.c` uses `char entries[100][1024]` and a
count. `remember()` does the duplicate check and the `memmove` that drops the
oldest entry. `history_add()` ignores whitespace-only lines, adds to memory, and
appends to the file with `fprintf(f, "%ld\t%s\n", (long)time(NULL), line)`.
`history_init()` strips the timestamp prefix on load, so the in-memory list and
the numbering look like a plain history file. `history_expand()` handles `!!`,
`!n`, and the error cases, and writes into a buffer owned by the caller.

**Real Linux example.** Bash uses `HISTFILE`, `HISTSIZE`, `HISTCONTROL`, and
`HISTTIMEFORMAT`; `fc` edits and re-runs history entries. Most shells create the
history file with mode 0600 so other users cannot read it. Our `fopen(path, "a")`
uses the process umask, which usually gives 0644; that is a privacy limitation we
would fix by calling `chmod()` or `open()` with 0600.

**Viva check.** Why does the file store `<epoch>\t<command>`, and why is the
timestamp stripped when the file is loaded?

**Answer.** The timestamp turns the history file into a log as well as a list, so
`history -t` can show when each command ran without keeping a second file. When we
load the file we only want the command text in memory; leaving the epoch in would
change the command and break `!n`, so `history_init()` detects the digit + tab
prefix and skips it. A file written by an older version without timestamps still
loads, because the check simply fails and the whole line is used.

---

## One last thing

If you can explain the six steps of the shell loop and point to the function that
implements each one, you can answer most of the viva:

1. print the prompt → `print_prompt()`
2. read a line → `fgets()` in `main()`
3. expand history → `history_expand()`
4. record it → `history_add()`
5. parse it → `parse_line()`
6. run it → `execute_pipeline()`, then `wait_foreground()` or `jobs_add()`

The rest is detail: which function closes a pipe, which one resets a signal, and
which one reads `/proc`. Keep the flow in your head and the details follow.
