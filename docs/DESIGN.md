# Design

This document describes how `mysh` is put together: the module map, the data
structures, the decisions behind them, and the parts that are deliberately not
implemented.

## 1. Architecture

```mermaid
flowchart LR
    KB([keyboard]) --> MAIN[main.c<br/>REPL: prompt, read, time]
    MAIN --> HIST[history.c<br/>memory + ~/.mysh_history]
    MAIN --> PARSE[parser.c<br/>text -> Pipeline]
    PARSE --> EXEC[executor.c<br/>fork, pipe, dup2, execvp, waitpid]
    EXEC --> BUILT[builtins.c<br/>cd, pwd, help, exit, export]
    EXEC --> JOBS[jobs.c<br/>job table, SIGCHLD, SIGINT, SIGTSTP]
    BUILT --> SYSMON[sysmon.c<br/>reads /proc]
    JOBS --> KERNEL[(Linux kernel<br/>processes, signals, /proc)]
    EXEC --> KERNEL
```

The shared vocabulary lives in `include/shell.h`: the limits, the `Command` and
`Pipeline` structures, and `last_status`, which `$?` reads.

## 2. Module responsibilities

| Module | Responsibility (one sentence) |
|---|---|
| `src/main.c` | Runs the REPL: print the prompt, read a line, expand and record history, parse, execute, and print how long it took. |
| `src/parser.c` | Turns one line of text into a `Pipeline` of `Command`s, handling quoting, `$VAR`, `$?`, `~` and the operators. |
| `src/executor.c` | Turns a `Pipeline` into real processes using `pipe()`, `fork()`, `dup2()`, `execvp()` and `waitpid()`. |
| `src/builtins.c` | Implements the commands that must change or read the shell's own state, and dispatches names to them. |
| `src/history.c` | Keeps the last 100 commands, appends a timestamped log to `~/.mysh_history`, and expands `!!` / `!n`. |
| `src/jobs.c` | Tracks background and stopped pipelines and installs the signal handlers. |
| `src/sysmon.c` | Reads `/proc` and prints uptime, load, CPU usage, memory and the shell's children. |
| `tests/run_tests.sh` | Starts the real binary and checks 73 end-to-end behaviours. |

## 3. Key data structures

### `Command` — one stage of a pipeline

| Field | Meaning |
|---|---|
| `words[MAX_ARGS][WORD_MAX]` | Owns the text of every argument. |
| `argv[MAX_ARGS + 1]` | Pointers into `words`, `NULL`-terminated; the exact shape `execvp()` wants. |
| `argc` | Number of arguments. |
| `infile[WORD_MAX]`, `has_infile` | Input redirection target, if any. |
| `outfile[WORD_MAX]`, `has_outfile`, `append` | Output redirection target and whether it appends. |

`argv` points into `words`, so a parsed `Pipeline` must be passed by pointer and
never copied by value.

### `Pipeline` — one input line

| Field | Meaning |
|---|---|
| `cmds[MAX_STAGES]` | Up to eight commands joined by `|`. |
| `ncmds` | Number of commands in this line. |
| `background` | Set by a trailing `&`. |
| `raw[LINE_MAX_LEN]` | Original text, shown by `jobs`. |

### `Job` — one background or stopped pipeline

| Field | Meaning |
|---|---|
| `id` | The number printed by `jobs` (`[1]`, `[2]`, ...). |
| `lead_pid` | First pid, kept for display. |
| `pids[MAX_STAGES]` | Every stage of the pipeline; a slot becomes 0 once reaped. |
| `npids` | Number of live pid slots. |
| `state` | `JOB_FREE`, `JOB_RUNNING`, `JOB_STOPPED` or `JOB_DONE`. |
| `cmdline[JOB_CMDLEN]` | Command text shown by `jobs`. |

### History

- In memory: `char entries[HISTORY_MAX][LINE_MAX_LEN]`, plus `count`.
- On disk: `~/.mysh_history`, one line per command as
  `<epoch seconds>\t<command>`.

## 4. One command end to end

```mermaid
sequenceDiagram
    participant U as user
    participant M as main.c
    participant H as history.c
    participant P as parser.c
    participant E as executor.c
    participant K as kernel
    U->>M: types a line
    M->>H: history_expand, history_add
    M->>P: parse_line
    P-->>M: Pipeline
    M->>E: execute_pipeline
    E->>K: pipe, fork, dup2, execvp
    E->>K: waitpid (foreground) or job table (background)
    K-->>E: exit status
    E-->>M: last_status
    M-->>U: prompt + [x.x ms]
```

For `ls -l | grep .c | wc -l > out.txt`:

1. `parse_line` builds three `Command`s; only the last has `has_outfile`.
2. `execute_pipeline` creates two pipes.
3. All three children are forked before the parent waits for any of them.
4. Each child duplicates the pipe ends it needs, applies file redirection, closes
   every pipe descriptor, resets signals, then calls the builtin or `execvp`.
5. The parent closes both pipes and waits with `WUNTRACED`.

## 5. Design decisions and rejected alternatives

| Decision | Why | Rejected alternative |
|---|---|---|
| C11 with POSIX APIs | The course requires C; `fork`, `pipe`, `dup2` and `execvp` are C APIs. | C++ (adds traps around `fork`/`exec` without simplifying the OS calls). |
| Fixed-size arrays, no heap | No leaks, double-frees or ownership rules; cleanup is `memset`. | `malloc`/`strdup` per token (more flexible, more to explain and to get wrong). |
| Builtins run in the shell process | `cd`, `export` and `exit` must change the shell itself. | Fork every command (a child's `chdir` would die with the child). |
| A builtin inside a pipeline runs in the child | Its output must go into the pipe. | Special-casing `pwd | wc -l` in the parser. |
| Fork every pipeline stage before waiting | Waiting stage by stage deadlocks when a writer fills the pipe buffer. | Sequential `fork` → `wait` (hangs on `yes | head -1`). |
| Shell ignores `SIGINT`/`SIGTSTP`; children reset them | The terminal signals the whole foreground process group, which includes the shell. | Letting the shell die on Ctrl+C. |
| No `setpgid`/`tcsetpgrp` | Keeps the code small; children stay in the shell's group, so `SIGCONT` is enough for `fg`/`bg`. | Full POSIX terminal job control (more code, not needed for the demo). |
| History appended on every command | A crash does not lose the commands typed so far. | Writing the file only at exit (loses the session on a crash). |
| Timing printed to stderr | `cmd > file` must not put `[x.x ms]` inside the file. | Printing the duration to stdout. |
| CPU usage from two `/proc/stat` samples | The kernel stores counters, not a percentage. | Reading a single sample and guessing. |

## 6. Limits

| Constant | Value | Meaning |
|---|---|---|
| `MAX_ARGS` | 32 | Arguments in one command. |
| `MAX_STAGES` | 8 | Commands in one pipeline. |
| `MAX_JOBS` | 32 | Background jobs tracked at once. |
| `LINE_MAX_LEN` | 1024 | Input line length. |
| `WORD_MAX` | 256 | One word after expansion. |
| `HISTORY_MAX` | 100 | Commands kept in memory. |
| `JOB_CMDLEN` | 256 | Command text shown by `jobs`. |

These are deliberate. A production shell would grow them or use a dynamic
parser.

## 7. Known limitations

- Not a login shell; do not add it to `/etc/passwd`.
- `fg`/`bg` rely on jobs staying in the shell's process group, so there is no
  full terminal ownership (`tcsetpgrp` is not used).
- A background job's stdout is still the terminal, so its output can interleave
  with the prompt.
- A variable value is not split on spaces: `VAR="a b"` becomes one argument.
- No globbing, `&&`, `||`, `;`, subshells or `2>`.
- The `SIGCHLD` handler touches the job table without blocking the signal; this
  is safe enough for a single-threaded shell but a stricter implementation would
  use `sigprocmask`.
- `sysmon` needs Linux `/proc`; on other systems the shell works but `sysmon`
  reports that `/proc` is missing.
