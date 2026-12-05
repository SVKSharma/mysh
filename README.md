<div align="center">

<h1 style="font-size: 3rem; font-weight: 800;">
	🖥️ mysh / <font color="#4E7FB8">Advanced Mini Shell with Live Process Monitor</font>
</h1>

<h3 style="font-size: 1.1rem; font-weight: 700;"><font color="#4E7FB8">CSE 322 · Operating System Lab · Metropolitan University, Sylhet</font></h3>

<h2 style="font-size: 1.6rem; font-weight: 800;">Fork it. Pipe it. Watch it run.</h2>

A Unix-like command-line shell written in C11 on Linux: it parses a line, builds a pipeline, spawns real processes with `fork()` and `execvp()`, moves data through pipes, and shows live kernel data from `/proc`.

</div>

<p align="center">
  <img src="docs/demo.svg" alt="A captured mysh session: a pipeline, redirection, a background job, sysmon and history" width="760">
</p>

<p align="center"><em>A real session captured from mysh: pipeline, redirection, background job, sysmon and history.</em></p>

---

## 🔗 Project Links

| Resource | Link |
| --- | --- |
| 💻 **Repository** | [SVKSharma/mysh](https://github.com/SVKSharma/mysh) |
| 📚 **Documentation** | [docs/](docs/) — design, OS concepts, user guide, test report |
| 👥 **Showvik Sharma** | [github.com/SVKSharma](https://github.com/SVKSharma) |
| 👥 **Nihal** | [github.com/fmnihal459](https://github.com/fmnihal459) |
| 👥 **Raisa** | [github.com/raisa0-catt](https://github.com/raisa0-catt) |

> **Build and run:** `make && ./mysh`. The shell needs only a C compiler and a Linux system (Ubuntu, Fedora, or WSL2). There are no libraries to install.

---

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">About mysh</font></h2>

`mysh` is a small shell that does the real work instead of pretending:

- It reads a line with `fgets`, expands `$VAR` and `!!`, and splits it into words.
- It creates a child with `fork()`, wires file descriptors with `pipe()` and `dup2()`, and replaces the child with `execvp()`.
- It waits with `waitpid`, reaps background children with `SIGCHLD`, and survives `Ctrl+C` and `Ctrl+Z`.
- It keeps command history in `~/.mysh_history` and reads live system statistics from `/proc`.

Everything is built from fixed-size arrays, so there is no `malloc`, no `free`, and no memory-ownership puzzle. The code is intentionally small: 2,014 lines in seven source files (2,256 with the headers), header comments included.

> **Parse a line, fork a process, wait for it, repeat.**

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">🌟 Key Features</font></h2>

- **Interactive REPL:** a coloured prompt that shows the current directory, the time each command took, a banner on startup, and a clean exit on `exit`, `Ctrl+D`, or end of input.
- **Tokenizer and parser:** whitespace splitting, single quotes, double quotes, backslash escapes, and a fixed-size `Pipeline` structure.
- **Variable expansion:** `$HOME`, `${VAR}`, `$?` for the last exit status, and a leading `~` that expands to `$HOME`.
- **External commands:** any program on `PATH` runs through `fork()` + `execvp()`, including `ls`, `grep`, `cat`, `gcc`, and `seq`.
- **Builtins:** `cd`, `pwd`, `help`, `exit`, `export`, `history`, `jobs`, `fg`, `bg`, and `sysmon`. `cd` and `export` run in the shell process because they must change the shell's own state.
- **I/O redirection:** `<` for stdin, `>` to create or truncate a file, and `>>` to append. Files take priority over pipes, so `cmd > f | next` writes to `f`.
- **Multi-stage pipelines:** up to eight commands joined by `|`, with all children forked before the parent waits, so large data does not deadlock.
- **Background jobs:** a trailing `&` returns to the prompt immediately. `jobs` shows `Running`, `Stopped`, and `Done` entries with a stable job number, and `fg` / `bg` resume a job that `Ctrl+Z` stopped.
- **Zombie prevention:** a `SIGCHLD` handler reaps tracked jobs, and a non-blocking `waitpid(-1, ..., WNOHANG)` sweep catches anything else.
- **Safe signals:** the shell ignores `SIGINT` and `SIGTSTP`; every child resets them to `SIG_DFL` before `exec`. `Ctrl+C` interrupts the foreground command, and `Ctrl+Z` stops it without killing the shell.
- **Persistent history:** `~/.mysh_history` is appended after every accepted command as `<epoch>\t<command>`, loaded at startup, and searched with `history <text>`. `history -t` prints the same log with readable timestamps, and `!!` and `!n` expand before parsing.
- **Live `/proc` dashboard:** `sysmon` prints the shell's PID, uptime, load average, a CPU usage sample from `/proc/stat`, memory, the number of background jobs, and a table of child processes with state, CPU time, and RSS.
- **Small, testable design:** 73 end-to-end tests, a `make debug` build with AddressSanitizer and UBSan, and a `make valgrind` target. Both sanitizers and Valgrind report zero errors on the test session.

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">🧠 OS Concepts Demonstrated</font></h2>

| Concept | System calls | Where it appears |
| --- | --- | --- |
| Process creation and loading | `fork()`, `execvp()` | `src/executor.c` |
| Process synchronization | `waitpid()`, `WNOHANG`, `WUNTRACED` | `src/executor.c`, `src/jobs.c` |
| File descriptor manipulation | `open()`, `close()`, `dup2()` | `src/executor.c` |
| Inter-process communication | `pipe()` | `src/executor.c` |
| Signal handling | `sigaction()`, `SIGINT`, `SIGTSTP`, `SIGCHLD` | `src/jobs.c` |
| Environment and working directory | `chdir()`, `getcwd()`, `setenv()`, `getenv()` | `src/builtins.c` |
| Time measurement | `clock_gettime()`, `CLOCK_MONOTONIC`, `nanosleep()` | `src/main.c`, `src/sysmon.c` |
| Virtual filesystem | `opendir()`, `readdir()`, `fopen()` on `/proc` | `src/sysmon.c` |

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">🛠️ Technologies Used</font></h2>

- **Language:** C11 (`-std=c11`, POSIX 2008 APIs)
- **Compiler:** GCC or Clang
- **Build:** GNU Make
- **Platform:** Linux (Ubuntu, Fedora, WSL2, or any system with `/proc`)
- **Testing:** Bash end-to-end test script, `make test`
- **Debugging:** AddressSanitizer, UBSan, Valgrind, `strace`, `gdb`
- **Version control:** Git and GitHub

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">📂 Project Structure</font></h2>

```text
mysh/
├── include/
│   ├── shell.h          # limits, Command, Pipeline, last_status
│   ├── parser.h         # parse_line
│   ├── executor.h       # execute_pipeline
│   ├── builtins.h       # is_builtin, run_builtin
│   ├── history.h        # history storage and expansion
│   ├── jobs.h           # job table and signal interface
│   └── sysmon.h         # run_sysmon
├── src/
│   ├── main.c           # REPL: prompt, read, expand, parse, execute
│   ├── parser.c         # tokenizer, quoting, expansion, pipeline builder
│   ├── executor.c       # fork, pipe, dup2, execvp, waitpid
│   ├── builtins.c       # cd, pwd, help, exit, export, fg, bg, dispatch
│   ├── history.c        # fixed array, timestamped log, !! and !n
│   ├── jobs.c           # job table, SIGCHLD, fg and bg
│   └── sysmon.c         # /proc uptime, cpu, memory, child table
├── tests/
│   └── run_tests.sh     # 73 end-to-end checks
├── examples/
│   ├── demo.sh          # scripted smoke demo
│   └── README.md        # the three-minute live demo
├── docs/
│   ├── PROPOSAL.md      # approved idea and scope
│   ├── DESIGN.md        # architecture, data structures, decisions
│   ├── OS_CONCEPTS.md   # the theory, in the team's words
│   ├── USER_GUIDE.md    # every command and operator
│   ├── CODE_EXPLANATIONS.md
│   ├── AI_USAGE_LOG.md
│   ├── TEST_REPORT.md   # 73 checks, results and bug log
│   ├── GIT_HISTORY.md   # commit roadmap and ownership
│   ├── demo.svg         # real captured session
│   ├── slides.pdf       # presentation deck
│   └── progress/        # weekly reports
├── .github/             # issue and pull request templates
├── Makefile
├── README.md            # this document
└── LICENSE
```

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">🚀 Installation and First Run</font></h2>

### 1. Clone

```bash
git clone https://github.com/SVKSharma/mysh.git
cd mysh
```

### 2. Build

```bash
make
```

The Makefile compiles every file in `src/` with `-Wall -Wextra -g` and links `./mysh`.

### 3. Run

```bash
./mysh
```

```text
mysh - type 'help' for commands, 'exit' to quit
mysh:/home/user$ pwd
/home/user
[0.4 ms] mysh:/home/user$ echo hello | wc -c
6
[1.1 ms] mysh:/home/user$ exit
```

The prompt is printed in bold blue and the `[0.4 ms]` tag before it is the time the
previous command took, written to stderr so it never lands inside a redirected
file.

### 4. Test

```bash
make test
```

```text
----------------------------------------
passed: 73   failed: 0   skipped: 0
```

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">🧪 Available Commands</font></h2>

```bash
make            # build ./mysh
make run        # build and start the shell
make test       # build and run the test suite
make debug      # rebuild with AddressSanitizer and UBSan
make valgrind   # run the shell under Valgrind
make clean      # remove objects and binaries
```

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">💻 Usage</font></h2>

```sh
# files and directories
pwd
cd /tmp
cd ~
ls -l

# expansion
export GREETING=hello
echo "$GREETING world"
echo '$GREETING is literal'
echo "last status: $?"

# redirection
ls > listing.txt
echo "second line" >> listing.txt
wc -l < listing.txt

# pipelines
ls | wc -l
seq 1 100 | grep 7 | wc -l

# background jobs
sleep 30 &
jobs
bg
fg

# signals
sleep 100        # press Ctrl+C to interrupt, Ctrl+Z to stop, then fg or bg

# history
history
history git
history -t
!!

# system report
sysmon

# leave
exit
```

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">📖 How the Shell Works</font></h2>

### 1. Read

`main.c` prints the prompt and reads one line with `fgets`. Output is unbuffered (`setvbuf(stdout, NULL, _IONBF, 0)`) so the prompt and a child's output stay in order, and a forked child cannot inherit a half-full buffer.

### 2. Expand and record

`history_expand` turns a leading `!!` or `!n` into the matching entry. The expanded line is stored with `history_add`, which updates the fixed array and appends one line to `~/.mysh_history`:

```text
1764428400	echo hello
```

The epoch stamp is what makes the file a log, not just a list. `history -t` reads the same file and formats the stamp with `strftime`; `history_init` strips it again on load, and a line with no stamp still loads, so an older file is not lost.

### 3. Parse

`parser.c` walks the line character by character. It splits words, handles quotes, expands `$VAR`, `${VAR}`, `$?` and `~`, and emits operators (`|`, `<`, `>`, `>>`, `&`) as their own tokens. `parse_line` then fills a `Pipeline`:

```c
typedef struct {
    char  words[MAX_ARGS][WORD_MAX];   /* the text */
    char *argv[MAX_ARGS + 1];          /* pointers into words */
    int   argc;
    char  infile[WORD_MAX];
    int   has_infile;
    char  outfile[WORD_MAX];
    int   has_outfile;
    int   append;
} Command;
```

`argv` points into `words`, which is exactly the shape `execvp` wants. No heap allocation is involved, and the next `parse_line` resets the structure with `memset`.

### 4. Execute

A lone builtin runs in the shell process so `cd` and `export` can change shell state. Everything else:

1. Create `n-1` pipes.
2. `fork` every stage before waiting for any of them.
3. In each child: `dup2` the pipe ends, apply file redirection, redirect a background job's stdin from `/dev/null`, close every pipe descriptor, reset signals, then run the builtin or `execvp`.
4. In the parent: close all pipe descriptors.
5. Foreground: `waitpid(..., WUNTRACED)` each child and keep the last status. A stopped stage is registered with the job table instead of being dropped. Background: record the job and return to the prompt.
6. Back in the loop, `clock_gettime(CLOCK_MONOTONIC)` around the call gives the duration in the prompt; `CLOCK_MONOTONIC` is used because it never jumps when the wall clock is adjusted.

### 5. Record the status

`last_status` is the exit code of the last foreground command. `$?` reads it on the next line. A command that cannot be executed leaves the child with `exit(1)`, as the specification asks, and prints `mysh: <cmd>: <reason>`.

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">🔐 Signals and Job Control</font></h2>

| Signal | Key | Shell | Child |
| --- | --- | --- | --- |
| `SIGINT` | `Ctrl+C` | ignored | reset to default, so it can be interrupted |
| `SIGTSTP` | `Ctrl+Z` | ignored | reset to default, so it can be stopped |
| `SIGCHLD` | process exit | custom handler reaps tracked jobs | reset to default before `exec` |

The shell never suspends itself. When `waitpid` reports `WIFSTOPPED`, the stopped pipeline is added to the job table with its pids intact, so `jobs` shows it and `fg` or `bg` can resume it:

- `bg` sends `SIGCONT` to every pid and leaves the job in the background.
- `fg` sends `SIGCONT`, then waits for those pids and returns their status, so the next prompt still shows `$?` from the resumed command.

Without an argument both pick the newest live job; `fg 2` and `fg %2` both work. The shell does not call `setpgid` or `tcsetpgrp`, so the job shares the shell's process group. That is why `SIGCONT` plus `waitpid` is enough here, and why a second `Ctrl+Z` still stops it: the terminal delivers the signal to the group.

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">📈 The `sysmon` Dashboard</font></h2>

`sysmon` reads the kernel's virtual `/proc` filesystem:

| Path | Used for |
| --- | --- |
| `/proc/uptime` | uptime |
| `/proc/loadavg` | 1, 5, 15 minute load average |
| `/proc/stat` | total and idle CPU ticks, for the usage sample |
| `/proc/meminfo` | total, free, available memory |
| `/proc/<pid>/stat` | state, ppid, CPU time, RSS, command name |

The command name in `stat` is inside parentheses and may contain spaces or parentheses, so the parser finds the **last** `)` and reads the fields after it. Field 3 is state, 4 is `ppid`, 14 and 15 are user and system CPU ticks, and 24 is RSS in pages. CPU seconds are `(utime + stime) / sysconf(_SC_CLK_TCK)`.

CPU usage is the one value the kernel does not store; it is a difference. `read_cpu_ticks` reads the first `cpu` line of `/proc/stat`, which is the sum over all cores, and `print_cpu` samples it twice 200 ms apart:

```text
usage = (total2 - total1 - (idle2 - idle1)) / (total2 - total1) * 100
```

`guest` and `guest_nice` are left out of the total because the kernel already counts them inside `user` and `nice`.

Example:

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

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">⚙️ Design Decisions</font></h2>

- **C, not C++.** The proposal specifies C11, and POSIX APIs are C APIs. C++ does not make `fork`, `pipe`, `dup2`, or `execvp` simpler.
- **Fixed arrays, no `malloc`.** There are no leaks, double-frees, or ownership rules. Cleanup is `memset`. The trade-off is documented limits.
- **Builtins in the shell process.** `cd` and `export` must affect the shell itself; a forked child would change only its own state. A builtin inside a pipeline runs in the child so its output goes into the pipe.
- **All children forked before waiting.** Waiting stage by stage would deadlock when a pipeline moves more data than the pipe buffer.
- **The shell ignores `SIGINT` and `SIGTSTP`.** Ignored signals survive `exec`, so every child resets them before running the real program.

### Limits

| Constant | Value | Meaning |
| --- | --- | --- |
| `MAX_ARGS` | 32 | arguments in one command |
| `MAX_STAGES` | 8 | commands in one pipeline |
| `MAX_JOBS` | 32 | tracked background jobs |
| `LINE_MAX_LEN` | 1024 | input line length |
| `WORD_MAX` | 256 | one word after expansion |
| `HISTORY_MAX` | 100 | remembered commands |
| `JOB_CMDLEN` | 256 | command text shown by `jobs` |

These are deliberate. A production shell would grow them or use a dynamic parser.

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">🧪 Test Coverage</font></h2>

`tests/run_tests.sh` starts the real binary for every test and uses a temporary `HOME`, so the real history file is never touched.

| Area | Tests |
| --- | ---: |
| Startup and prompt | 5 |
| Word splitting and quotes | 6 |
| Builtins | 11 |
| Redirection | 8 |
| Pipes | 6 |
| Syntax errors | 4 |
| Background jobs and `sysmon` | 8 |
| `fg` and `bg` | 6 |
| Exec failure and exit status | 4 |
| Zombie reaping and signals | 3 |
| History | 10 |
| Prompt colour and timing | 2 |
| **Total** | **73** |

The signal tests use a FIFO to keep the shell alive, send `SIGINT` or `SIGTSTP` to the foreground child, and check that the shell still reads the next command. The `fg`/`bg` test does the same, then resumes the stopped job and confirms `jobs` shows it `Running` again. Where a container refuses to deliver `SIGTSTP` (POSIX discards it for an orphaned process group), that test is skipped rather than failed, so the suite stays honest outside a real terminal.

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">🧭 Demo Script</font></h2>

Run `./mysh`, then paste these one at a time:

```sh
pwd
cd /tmp
pwd
cd ~
help

echo hello world
echo "spaces   stay"
echo '$HOME is literal'
echo "$HOME expands"

ls > listing.txt
echo "second line" >> listing.txt
wc -l < listing.txt
cat listing.txt

ls | wc -l
seq 1 100 | grep 7 | wc -l

sleep 30 &
jobs
sysmon
bg
jobs

sleep 100        # press Ctrl+C

history
history sleep
history -t
!!

exit
```

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">📚 Documentation</font></h2>

| Document | What it covers |
| --- | --- |
| [`docs/PROPOSAL.md`](docs/PROPOSAL.md) | The approved idea and the scope that was built |
| [`docs/DESIGN.md`](docs/DESIGN.md) | Architecture, data structures and design decisions |
| [`docs/OS_CONCEPTS.md`](docs/OS_CONCEPTS.md) | The OS theory in the team's own words |
| [`docs/USER_GUIDE.md`](docs/USER_GUIDE.md) | Every command, operator and error message |
| [`docs/CODE_EXPLANATIONS.md`](docs/CODE_EXPLANATIONS.md) | File-by-file and function-by-function notes |
| [`docs/AI_USAGE_LOG.md`](docs/AI_USAGE_LOG.md) | Honest record of AI assistance |
| [`docs/TEST_REPORT.md`](docs/TEST_REPORT.md) | 73 checks, results, and the bugs fixed |
| [`docs/GIT_HISTORY.md`](docs/GIT_HISTORY.md) | The commit roadmap and ownership |
| [`docs/progress/`](docs/progress/) | Weekly progress reports |

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">🤝 Team and Contributions</font></h2>

| Member | Student ID | GitHub | Responsibility |
| --- | --- | --- | --- |
| **Showvik Sharma** | 242-115-235 | [SVKSharma](https://github.com/SVKSharma) | Core: `shell.h`, `main.c`, `parser.c`, `executor.c`, `jobs.c` |
| **Fardin Mahtab Nihal Khan** | 242-115-206 | [fmnihal459](https://github.com/fmnihal459) | Features: `builtins.c`, `history.c` |
| **Maisha Farjana Raisa** | 242-115-238 | [raisa0-catt](https://github.com/raisa0-catt) | QA: `sysmon.c`, `tests/run_tests.sh`, documentation |

Each member owns their modules and committed them one piece at a time, so the git log maps file by file onto the table above. Showvik carried the core; Nihal and Raisa also picked up follow-up issues in their own modules, which is where the timestamped history log, `history -t`, the `/proc/stat` CPU line, and the tests for the new behaviour came from.

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">✅ Project Notes</font></h2>

- The shell is not a login shell. Do not add it to `/etc/passwd`.
- `fg` and `bg` work because children stay in the shell's process group. A shell that put each job in its own group would also need `tcsetpgrp` to hand the terminal over.
- A background job's stdout is still the terminal, so its output can interleave with the prompt.
- `$VAR` expansion does not split the value on spaces. `VAR="a b"` becomes one argument.
- Globbing (`*.c`), `&&`, `||`, `;`, subshells, and `2>` are not implemented.
- The project targets Linux because `sysmon` reads `/proc`. On macOS the rest of the shell works, but `sysmon` reports that `/proc` is missing.

Thank you for reading. `mysh` was built for the **CSE 322 Operating System Lab** to show process creation, pipes, redirection, signals, and the `/proc` filesystem in one readable C program.

---

<div align="center">

Built with 🐧 by <a href="https://github.com/SVKSharma">Showvik</a>, <a href="https://github.com/fmnihal459">Nihal</a>, and <a href="https://github.com/raisa0-catt">Raisa</a>

</div>
