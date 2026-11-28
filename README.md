<div align="center">

<h1 style="font-size: 3rem; font-weight: 800;">
	🖥️ mysh / <font color="#4E7FB8">Advanced Mini Shell with Live Process Monitor</font>
</h1>

<h3 style="font-size: 1.1rem; font-weight: 700;"><font color="#4E7FB8">CSE 322 · Operating System Lab · Metropolitan University, Sylhet</font></h3>

<h2 style="font-size: 1.6rem; font-weight: 800;">Fork it. Pipe it. Watch it run.</h2>

A Unix-like command-line shell written in C11 on Linux: it parses a line, builds a pipeline, spawns real processes with `fork()` and `execvp()`, moves data through pipes, and shows live kernel data from `/proc`.

</div>

---

## 🔗 Project Links

| Resource | Link |
| --- | --- |
| 💻 **Repository** | [SVKSharma/mysh](https://github.com/SVKSharma/mysh) |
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

Everything is built from fixed-size arrays, so there is no `malloc`, no `free`, and no memory-ownership puzzle. The code is intentionally small: about 1,600 lines of C in seven source files.

> **Parse a line, fork a process, wait for it, repeat.**

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">🌟 Key Features</font></h2>

- **Interactive REPL:** a prompt that shows the current directory (`mysh:/home/user$ `), a banner on startup, and a clean exit on `exit`, `Ctrl+D`, or end of input.
- **Tokenizer and parser:** whitespace splitting, single quotes, double quotes, backslash escapes, and a fixed-size `Pipeline` structure.
- **Variable expansion:** `$HOME`, `${VAR}`, `$?` for the last exit status, and a leading `~` that expands to `$HOME`.
- **External commands:** any program on `PATH` runs through `fork()` + `execvp()`, including `ls`, `grep`, `cat`, `gcc`, and `seq`.
- **Builtins:** `cd`, `pwd`, `help`, `exit`, `export`, `history`, `jobs`, and `sysmon`. `cd` and `export` run in the shell process because they must change the shell's own state.
- **I/O redirection:** `<` for stdin, `>` to create or truncate a file, and `>>` to append. Files take priority over pipes, so `cmd > f | next` writes to `f`.
- **Multi-stage pipelines:** up to eight commands joined by `|`, with all children forked before the parent waits, so large data does not deadlock.
- **Background jobs:** a trailing `&` returns to the prompt immediately. `jobs` shows `Running`, `Stopped`, and `Done` entries with a stable job number.
- **Zombie prevention:** a `SIGCHLD` handler reaps tracked jobs, and a non-blocking `waitpid(-1, ..., WNOHANG)` sweep catches anything else.
- **Safe signals:** the shell ignores `SIGINT` and `SIGTSTP`; every child resets them to `SIG_DFL` before `exec`. `Ctrl+C` interrupts the foreground command, and `Ctrl+Z` stops it without killing the shell.
- **Persistent history:** `~/.mysh_history` is appended after every accepted command, loaded at startup, and searched with `history <text>`. `!!` and `!n` expand before parsing.
- **Live `/proc` dashboard:** `sysmon` prints the shell's PID, uptime, load average, memory, the number of background jobs, and a table of child processes with state, CPU time, and RSS.
- **Small, testable design:** 56 end-to-end tests, a `make debug` build with AddressSanitizer and UBSan, and a `make valgrind` target.

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">🧠 OS Concepts Demonstrated</font></h2>

| Concept | System calls | Where it appears |
| --- | --- | --- |
| Process creation and loading | `fork()`, `execvp()` | `src/executor.c` |
| Process synchronization | `waitpid()`, `WNOHANG`, `WUNTRACED` | `src/executor.c`, `src/jobs.c` |
| File descriptor manipulation | `open()`, `close()`, `dup2()` | `src/executor.c` |
| Inter-process communication | `pipe()` | `src/executor.c` |
| Signal handling | `sigaction()`, `SIGINT`, `SIGTSTP`, `SIGCHLD` | `src/jobs.c` |
| Environment and working directory | `chdir()`, `getcwd()`, `setenv()`, `getenv()` | `src/builtins.c` |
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
│   ├── builtins.c       # cd, pwd, help, exit, export, dispatch
│   ├── history.c        # fixed array, ~/.mysh_history, !! and !n
│   ├── jobs.c           # job table, SIGCHLD, SIGINT, SIGTSTP
│   └── sysmon.c         # /proc uptime, memory, child table
├── tests/
│   └── run_tests.sh     # 56 end-to-end checks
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
mysh:/home/user$ echo hello | wc -c
6
mysh:/home/user$ exit
```

### 4. Test

```bash
make test
```

```text
----------------------------------------
passed: 56   failed: 0   skipped: 0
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

# signals
sleep 100        # press Ctrl+C to interrupt, Ctrl+Z to stop

# history
history
history git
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

`history_expand` turns a leading `!!` or `!n` into the matching entry. The expanded line is stored with `history_add`, which updates the fixed array and appends to `~/.mysh_history`.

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
5. Foreground: `waitpid(..., WUNTRACED)` each child and keep the last status. Background: record the job and return to the prompt.

### 5. Record the status

`last_status` is the exit code of the last foreground command. `$?` reads it on the next line.

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">🔐 Signals and Job Control</font></h2>

| Signal | Key | Shell | Child |
| --- | --- | --- | --- |
| `SIGINT` | `Ctrl+C` | ignored | reset to default, so it can be interrupted |
| `SIGTSTP` | `Ctrl+Z` | ignored | reset to default, so it can be stopped |
| `SIGCHLD` | process exit | custom handler reaps tracked jobs | reset to default before `exec` |

The shell never suspends itself. When `waitpid` reports `WIFSTOPPED`, it prints `[pid] Stopped` and returns to the prompt. `jobs` marks the job `Stopped`. Full `fg`/`bg` job control is left for a future version, together with process groups and `tcsetpgrp`.

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">📈 The `sysmon` Dashboard</font></h2>

`sysmon` reads the kernel's virtual `/proc` filesystem:

| Path | Used for |
| --- | --- |
| `/proc/uptime` | uptime |
| `/proc/loadavg` | 1, 5, 15 minute load average |
| `/proc/meminfo` | total, free, available memory |
| `/proc/<pid>/stat` | state, ppid, CPU time, RSS, command name |

The command name in `stat` is inside parentheses and may contain spaces or parentheses, so the parser finds the **last** `)` and reads the fields after it. Field 3 is state, 4 is `ppid`, 14 and 15 are user and system CPU ticks, and 24 is RSS in pages. CPU seconds are `(utime + stime) / sysconf(_SC_CLK_TCK)`.

Example:

```text
mysh pid        : 62717
parent pid      : 62227
uptime          : 49h 7m 52s
load average    : 1.21 1.14 1.06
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
| Background jobs and `sysmon` | 6 |
| Zombie reaping and signals | 3 |
| History | 7 |
| **Total** | **56** |

The signal tests use a FIFO to keep the shell alive, send `SIGINT` or `SIGTSTP` to the foreground child, and check that the shell still reads the next command.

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

sleep 100        # press Ctrl+C

history
history sleep
!!

exit
```

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">🤝 Team and Contributions</font></h2>

| Member | GitHub | Responsibility |
| --- | --- | --- |
| **Showvik Sharma** | [SVKSharma](https://github.com/SVKSharma) | Core: `shell.h`, `main.c`, `parser.c`, `executor.c`, `jobs.c` |
| **Nihal** | [fmnihal459](https://github.com/fmnihal459) | Features: `builtins.c`, `history.c` |
| **Raisa** | [raisa0-catt](https://github.com/raisa0-catt) | QA: `sysmon.c`, `tests/run_tests.sh`, documentation |

Each member owns their modules and committed them one piece at a time, so the git log maps file by file onto the table above.

<h2 style="font-size: 1.5rem; font-weight: 800;"><font color="#4E7FB8">✅ Project Notes</font></h2>

- The shell is not a login shell. Do not add it to `/etc/passwd`.
- `Ctrl+Z` stops the foreground job, but `fg` and `bg` are not implemented yet. Use `kill` to end a stopped job.
- A background job's stdout is still the terminal, so its output can interleave with the prompt.
- `$VAR` expansion does not split the value on spaces. `VAR="a b"` becomes one argument.
- Globbing (`*.c`), `&&`, `||`, `;`, subshells, and `2>` are not implemented.
- The project targets Linux because `sysmon` reads `/proc`. On macOS the rest of the shell works, but `sysmon` reports that `/proc` is missing.

Thank you for reading. `mysh` was built for the **CSE 322 Operating System Lab** to show process creation, pipes, redirection, signals, and the `/proc` filesystem in one readable C program.

---

<div align="center">

Built with 🐧 by <a href="https://github.com/SVKSharma">Showvik</a>, <a href="https://github.com/fmnihal459">Nihal</a>, and <a href="https://github.com/raisa0-catt">Raisa</a>

</div>
