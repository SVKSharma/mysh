# Project Proposal: Advanced Mini Shell (`mysh`)

**Course:** CSE 322 · Operating System Lab
**University:** Metropolitan University, Sylhet
**Instructor:** Khalid, Lecturer, Dept. of CSE
**Team:** Nigersaurus
**Project title:** Advanced Mini Shell with Live Process Monitor
**Language / platform:** C11 on Linux (POSIX system calls)

| Member | Student ID | Role |
|---|---|---|
| Showvik Sharma | 242-115-235 | Tech lead & core developer |
| Fardin Mahtab Nihal Khan | 242-115-206 | Feature developer |
| Maisha Farjana Raisa | 242-115-238 | QA & systems analyst |

---

## 1. Introduction

Command-line interpreters (shells) are the primary bridge between a user and the
operating system kernel. This project builds a Unix-like command shell in C,
called `mysh`, for Ubuntu Linux. Beyond ordinary command execution, `mysh`
contains a live process monitor that reads the Linux `/proc` virtual filesystem
and a persistent, timestamped command history.

## 2. Problem statement

Operating-system coursework often relies on abstract simulations that hide how
real system calls cooperate. Understanding process lifecycles, inter-process
communication, file-descriptor manipulation and signal handling requires direct
systems programming. Tracking background tasks and resource use without system
utilities is also inefficient. This project bridges theory and practice by
building a working shell environment that exposes those kernel–user interfaces.

## 3. Objectives

- Implement a robust read–eval–print loop (REPL) command interpreter in C.
- Manage process lifecycles with `fork()`, `execvp()` and `waitpid()`.
- Support input/output redirection (`<`, `>`, `>>`) and multi-stage pipelines (`|`).
- Handle shell signals safely (`SIGINT`, `SIGTSTP`, `SIGCHLD`) so an interrupt
  never terminates the main shell process.
- Provide a command memory system (`history`) with a persistent log
  (`~/.mysh_history`) and search.
- Provide an internal `sysmon` command that parses live kernel statistics from
  `/proc`.

## 4. Scope (MoSCoW)

### Must have (MVP)

- Interactive REPL with tokenization.
- External command execution through `fork()` + `execvp()` + `waitpid()`; the
  child exits with status 1 when `exec` fails.
- Builtins: `cd`, `pwd`, `exit`, `help`.
- `command not found` and empty input handled without crashing.
- Input/output redirection: `<`, `>`, `>>`.
- Single-stage and multi-stage pipes, with every unused pipe end closed.

### Should have

- Background jobs with `&` and zombie reaping (`SIGCHLD` handler plus a
  non-blocking `waitpid` sweep).
- Safe `SIGINT` and `SIGTSTP` handling: the shell survives and only the
  foreground child is affected.
- A `jobs` list and `fg` / `bg` job control.
- Persistent command history with search and `!!` / `!n` repeat.
- Environment variables (`export`, `$VAR`).

### Could have (implemented)

- `sysmon`, a built-in dashboard that reads `/proc/stat`, `/proc/meminfo`,
  `/proc/loadavg`, `/proc/uptime` and `/proc/<pid>/stat`.
- Timestamped command log and per-command execution-time display.
- Coloured prompt showing the current directory.
- A shell that reaps its own children and shows no zombies after a demo.

### Won't have (v1.0) / future work

- Tab completion, ghost-text suggestions, raw terminal mode.
- Shell grammar beyond one pipeline per line: no `;`, `&&`, `||`, subshells.
- Globbing (`*.c`), `2>` redirection, aliases.
- Separate process groups with `tcsetpgrp()` (see the design document).

## 5. Technologies and tools

| Component | Technology / tool |
|---|---|
| Programming language | C (C11, POSIX.1-2008) |
| Operating environment | Ubuntu Linux / WSL2 |
| Build automation | GNU Make and GCC (`-Wall -Wextra -g`) |
| System APIs | `fork`, `execvp`, `waitpid`, `pipe`, `dup2`, `open`, `close`, `sigaction`, `kill` |
| Kernel introspection | Linux virtual filesystem (`/proc/[pid]/stat`, `/proc/stat`, `/proc/meminfo`) |
| Version control | Git and GitHub (dev branch, merge to main) |
| Verification | Bash end-to-end suite, AddressSanitizer, UBSan, Valgrind |

## 6. Operating-system concepts

- **Process creation and control:** `fork()` duplicates the calling process;
  `execvp()` replaces the child image; `waitpid()` collects the status.
- **Process synchronization:** waiting for foreground children and reaping
  background children prevents zombies.
- **Inter-process communication:** `pipe()` plus `dup2()` connect the stages of
  a pipeline.
- **Signals:** `SIGINT`, `SIGTSTP` and `SIGCHLD` are routed so the shell survives
  while children behave normally.
- **File descriptors:** `open()`, `close()` and `dup2()` implement redirection.
- **Virtual filesystem:** `sysmon` reads kernel-generated files under `/proc`.
- **Environment and working directory:** `chdir()`, `getcwd()`, `setenv()` and
  `getenv()` keep shell state.

## 7. Methodology and timeline

The project followed an agile, vertical-slice plan over four weeks:

| Week | Goal | Delivered |
|---|---|---|
| 1 | Foundations | Headers and Makefile, tokenizer, `Pipeline` parser, executor start |
| 2 | MVP | `fork`/`exec`/`wait`, pipes, redirection, builtins, job table, history |
| 3 | Advanced features | `sysmon`, `export`, `jobs`, `fg`/`bg`, signals, persistent log |
| 4 | Testing and polish | 73 end-to-end tests, README, sanitizers, Valgrind, docs |

The actual commit history is listed in [`docs/GIT_HISTORY.md`](GIT_HISTORY.md).

## 8. Team division of labour

| Member | Modules |
|---|---|
| Showvik Sharma | `shell.h`, `main.c`, `parser.c`, `executor.c`, `jobs.c`, README, prompt/timing |
| Fardin Mahtab Nihal Khan | `builtins.c`, `history.c` |
| Maisha Farjana Raisa | `sysmon.c`, `tests/run_tests.sh`, documentation |

Each member can explain the whole flow; the split is for depth of ownership.

## 9. Testing and safety

Testing uses an automated Bash harness that starts the real binary for every
check and compares captured output. It covers startup, quoting, builtins,
redirection, pipes, syntax errors, background jobs, `fg`/`bg`, exec failure,
zombie reaping, signals, history and prompt timing. AddressSanitizer, UBSan and
Valgrind are used to check memory safety and leaks. The shell never calls
`system()` or `popen()`; every user command runs through `fork()` + `execvp()`.

## 10. Instructor-approved scope

The proposal was approved with changes: the project is the shell with the live
process monitor, the backup tool is dropped, and `sysmon` is the approved
shell + monitor combination. This table maps the assigned requirements to the
implementation.

| Requirement | Where it is implemented | Status |
|---|---|---|
| REPL and tokenizer with length checking | `src/main.c`, `src/parser.c` | done |
| `fork` + `execvp` + `waitpid`, child exits 1 on failed exec | `src/executor.c` | done |
| Builtins `cd`, `pwd`, `exit`, `help` | `src/builtins.c` | done |
| `command not found` and empty input | `src/executor.c`, `src/main.c` | done |
| Redirection `<`, `>`, `>>` | `src/executor.c` | done |
| Single and multi-stage pipes, unused ends closed | `src/executor.c` | done |
| Background jobs, zombie reaping | `src/executor.c`, `src/jobs.c` | done |
| Safe `SIGINT` / `SIGTSTP` | `src/jobs.c`, `src/executor.c` | done |
| `jobs`, `fg`, `bg` | `src/jobs.c`, `src/builtins.c` | done |
| Persistent history with search and `!!` | `src/history.c` | done |
| `sysmon` from `/proc` with CPU, memory and process list | `src/sysmon.c` | done |
| Environment variables and coloured prompt | `src/builtins.c`, `src/parser.c`, `src/main.c` | done |
| Timestamped command log and execution-time display | `src/history.c`, `src/main.c` | done |
| Optional backup built-in | not implemented (allowed to drop) | out of scope |

## 11. Conclusion

`mysh` connects core operating-system theory with a functional C program. By
combining process coordination, IPC pipelines and live `/proc` inspection, the
team delivered a systems project that can be demonstrated and explained line by
line.
