# Code Explanations

This file is the map we use before the viva. For every source file it answers the
same questions: what the file is for, which functions matter, which lines are easy
to get wrong, and which OS concept it demonstrates. The point is not to memorise
the code; it is to be able to open any file and explain why it is shaped that way.

## The whole project in sixty seconds

`main()` prints a prompt, reads a line, expands `!!`/`!n`, records the command,
and calls `parse_line()`. The parser turns the text into a `Pipeline` of
`Command`s. `execute_pipeline()` either runs a lone builtin in the shell (because
`cd` and `export` must change the shell) or forks one child per stage. Each child
wires its pipes and files with `dup2()`, resets the signals, and calls `execvp()`.
The parent waits for foreground children, or puts background children in the job
table. `SIGCHLD` and a non-blocking sweep reap finished children so the table does
not fill with zombies. `history.c` keeps the command list and the timestamped
file; `sysmon.c` reads `/proc` for the live report.

```text
keyboard
   │
   ▼
 main.c ──► history.c        expand !! / !n, record the line
   │
   ▼
 parser.c ──► Pipeline       words, quotes, $VAR, |, <, >, >>
   │
   ▼
 executor.c ──► fork/exec    pipes, dup2, waitpid, background jobs
   │                 │
   │                 ├──► builtins.c   cd, pwd, export, history, jobs, sysmon
   │                 └──► jobs.c       job table, SIGCHLD, fg/bg
   ▼
 sysmon.c ──► /proc          uptime, load, CPU, memory, child table
```

## Ownership

The owner wrote the first version and is the person to ask about that file. The
reviewer did a second read before the merge; the whole team also walked through
the main flow together. If your notes say a different reviewer, change the row.

| File | Owner | Reviewer | AI helped |
|---|---|---|---|
| `include/shell.h` | Showvik | Nihal | yes |
| `include/parser.h` | Showvik | Raisa | no |
| `include/executor.h` | Showvik | Nihal | no |
| `include/jobs.h` | Showvik | Raisa | no |
| `include/builtins.h` | Nihal | Showvik | no |
| `include/history.h` | Nihal | Showvik | no |
| `include/sysmon.h` | Raisa | Showvik | no |
| `src/main.c` | Showvik | Nihal | no |
| `src/parser.c` | Showvik | Raisa | yes |
| `src/executor.c` | Showvik | Nihal | yes |
| `src/jobs.c` | Showvik | Raisa | yes |
| `src/builtins.c` | Nihal | Showvik | yes |
| `src/history.c` | Nihal | Showvik | yes |
| `src/sysmon.c` | Raisa | Showvik | yes |
| `tests/run_tests.sh` | Raisa | Nihal | yes |
| `Makefile` | Showvik | Nihal | yes |

---

## `include/shell.h`

**Purpose.** This is the shared vocabulary. Every other file includes it, so the
limits, the `Command` structure, the `Pipeline` structure, and the global
`last_status` are defined in exactly one place. It is also where we wrote down the
"no heap" rule: everything is a fixed-size array, so there is nothing to free.

**OS concept.** The process model and fixed-size data structures.

**Key contents.**

| Item | Meaning |
|---|---|
| `MAX_ARGS` (32) | Maximum arguments in one command. |
| `MAX_STAGES` (8) | Maximum commands in one pipeline. |
| `MAX_JOBS` (32) | Maximum background jobs tracked at once. |
| `LINE_MAX_LEN` (1024) | Longest input line. |
| `WORD_MAX` (256) | Longest single word after expansion. |
| `HISTORY_MAX` (100) | Commands kept in memory. |
| `JOB_CMDLEN` (256) | Command text shown by `jobs`. |
| `Command` | One stage: `words[][]`, `argv[]`, `argc`, and the redirection fields. |
| `Pipeline` | `cmds[MAX_STAGES]`, `ncmds`, `background`, and `raw[]`. |
| `last_status` | Exit status of the last foreground command, read by `$?`. |

**Tricky lines.**

- `char *argv[MAX_ARGS + 1]` points into `words[MAX_ARGS][WORD_MAX]`. The pointers
  are only valid for the structure that owns the arrays. If you copy a `Pipeline`
  by value, the copy's `argv` entries still point into the original structure.
  That is why every function takes `Pipeline *` or `Command *`. This is the single
  most important line in the header.
- `MAX_ARGS + 1` leaves room for the `NULL` that `execvp()` requires.
- `PATH_MAX` is not defined on every system, so we provide a 4096 fallback.
- `last_status` is declared here and defined in `main.c`; `$?` reads it through
  `parser.c`.
- `Command` has only one `infile` and one `outfile`. A second `>` on the same
  command overwrites the first target instead of adding a second redirection.
  `echo hi > a > b` creates only `b`. We list this as a limitation rather than
  pretending it works like bash.

**Viva one-liner.** "This header defines the fixed-size `Command` and `Pipeline`
that the parser fills and the executor reads. `argv` points into `words`, so a
parsed pipeline must never be copied."

---

## `include/parser.h`

**Purpose.** A one-function interface: `parse_line()` takes a line of text and
fills a `Pipeline`. The return value carries the three outcomes the caller cares
about.

**OS concept.** Shell parsing.

**What it declares.**

| Function | Returns |
|---|---|
| `int parse_line(const char *line, Pipeline *p)` | `0` parsed, `1` empty line, `-1` syntax error (message already printed). |

**Tricky lines.**

- There is no `free_pipeline()`. The `Pipeline` owns its storage, and the next
  `parse_line()` resets it with `memset`. This is the practical benefit of the
  no-heap rule: the caller cannot leak a parsed command.
- `1` means "empty", not "error". `main.c` treats it as a no-op; a blank line is
  not a syntax error.
- A `-1` always comes with a message on stderr, and the pipeline is zeroed, so the
  caller cannot accidentally execute half a line.

**Viva one-liner.** "The parser is one call. It returns 0, 1, or -1, and it never
allocates, so there is nothing to free."

---

## `include/executor.h`

**Purpose.** The interface to the part that turns a `Pipeline` into real
processes.

**OS concept.** Process creation, pipes, redirection, and waiting.

**What it declares.**

| Function | Returns |
|---|---|
| `int execute_pipeline(Pipeline *p)` | Status of the last foreground stage, or `0` for a background job. |

**Tricky lines.**

- A lone builtin is run in the shell process, not forked. That is what makes `cd`
  and `export` work at all.
- A background pipeline returns 0 immediately after `jobs_add()`; the shell does
  not wait for it.
- The header takes a pointer because `Command.argv` points into the `Pipeline`.
  Passing by value would break the pointers.

**Viva one-liner.** "The executor is the fork/exec layer. It runs a lone builtin
in the shell, otherwise it forks one child per stage and waits or backgrounds the
pipeline."

---

## `include/jobs.h`

**Purpose.** Defines the `Job` structure and the job-control API. A job is one
pipeline, so it can contain several pids.

**OS concept.** Job control and signals.

**Key contents.**

| Item | Meaning |
|---|---|
| `JOB_FREE`, `JOB_RUNNING`, `JOB_STOPPED`, `JOB_DONE` | The four states of a slot. |
| `Job.id` | The number printed by `jobs`, e.g. `[2]`. |
| `Job.lead_pid` | First pid, kept for display. |
| `Job.pids[MAX_STAGES]` | Every pid in the pipeline; a slot becomes 0 when reaped. |
| `Job.npids` | How many slots are in use. |
| `Job.cmdline` | The command text shown by `jobs`. |
| `jobs_init`, `jobs_add`, `jobs_add_stopped`, `jobs_reap`, `jobs_list`, `jobs_running_count`, `jobs_fg`, `jobs_bg` | The API. |

**Tricky lines.**

- One `Job` holds all pids, not one pid, because `ls | grep x &` is a single job
  with two processes. Reaping one pid must not free the whole job until the last
  pid is gone; `clear_pid()` handles that.
- A stopped process keeps its pid; an exited one clears its slot. `note_status()`
  makes that distinction.
- `jobs_fg` and `jobs_bg` take the number that `jobs` prints. They accept both
  `2` and `%2`.

**Viva one-liner.** "A job is one pipeline. We keep every pid so `fg` can wait on
the exact processes and `bg` can send `SIGCONT` to all of them."

---

## `include/builtins.h`

**Purpose.** The interface for commands that run inside the shell.

**OS concept.** Shell state: the working directory and the environment.

**What it declares.**

| Function | Meaning |
|---|---|
| `int is_builtin(const char *name)` | `1` if the name is a builtin, else `0`. |
| `int run_builtin(Command *c)` | Runs it and returns its status. `exit` does not return. |

**Tricky lines.**

- `is_builtin()` is called by the executor before it decides to fork. If the
  command is a lone builtin, it runs in the shell. If it appears inside a
  pipeline, it runs in the child, so its stdout goes into the pipe.
- `run_builtin()` returns an `int`, but `exit` never returns; it calls `exit()`.
  The return type is there for the other builtins.

**Viva one-liner.** "Builtins are commands with no separate executable. They run
in the shell when they need to change shell state, and in the child when they are
part of a pipeline."

---

## `include/history.h`

**Purpose.** The interface to command memory and the timestamped history file.

**OS concept.** Persistent state.

**What it declares.**

| Function | Meaning |
|---|---|
| `history_init()` | Load `~/.mysh_history`; a missing file is fine. |
| `history_add()` | Add to memory and append to the file. |
| `history_print()` | Print the numbered in-memory list. |
| `history_print_timed()` | Print the file with readable timestamps (`history -t`). |
| `history_search()` | Print entries containing a substring. |
| `history_expand()` | Expand `!!` or `!n`; returns `1`, `0`, or `-1`. |

**Tricky lines.**

- `history_expand()` writes into a buffer owned by the caller. There is no
  allocation, so there is no ownership question.
- The return values are meaningful: `1` expanded, `0` no event designator (the
  line was copied unchanged), `-1` the requested entry does not exist.
- `history_add()` appends to the file immediately, not at exit. A crash does not
  lose the commands already typed.

**Viva one-liner.** "History is a fixed array in memory plus an append-only file
on disk. The file stores an epoch timestamp so `history -t` can show when each
command ran."

---

## `include/sysmon.h`

**Purpose.** One function, `run_sysmon()`, which prints the live `/proc` report.

**OS concept.** The `/proc` virtual filesystem.

**What it declares.**

| Function | Returns |
|---|---|
| `int run_sysmon(void)` | Always `0`; missing `/proc` files are handled inside. |

**Tricky lines.**

- The function has no arguments and no state. Everything it needs is in `/proc`
  and in the job table.
- It returns `0` even if some files are missing, because the shell should keep
  working on a system without `/proc`; the report prints `unknown` or an error
  for the missing part.

**Viva one-liner.** "`sysmon` is a set of small readers for `/proc` files, plus a
walk of `/proc` to find this shell's children."

---

## `src/main.c`

**Purpose.** The REPL. It prints the prompt, reads a line, expands and records
history, parses, executes, and prints how long the command took. It deliberately
contains no parsing or process logic of its own.

**OS concept.** The REPL loop and process timing.

**Key functions.**

| Function | What it does |
|---|---|
| `print_prompt()` | `getcwd()` and print `mysh:/path$ ` in bold blue. Falls back to `mysh$ ` if `getcwd()` fails. |
| `elapsed_ms()` | Millisecond difference between two `CLOCK_MONOTONIC` readings. |
| `main()` | The loop: reap, prompt, read, expand, record, parse, execute, time. |

**Tricky lines.**

- `setvbuf(stdout, NULL, _IONBF, 0)` makes stdout unbuffered. This keeps the
  prompt and a child's output in the right order, and it avoids the classic
  fork problem where a child inherits a half-full stdout buffer and prints it a
  second time.
- `fgets()` returns `NULL` on both EOF and error. The code checks `feof(stdin)`
  first, then `errno == EINTR`; on an interrupt it calls `clearerr(stdin)` and
  tries again. Blank lines are skipped with `continue`.
- `line[strcspn(line, "\n")] = '\0'` removes the newline. If there is no newline,
  `strcspn` returns the length and the assignment writes a NUL over the existing
  NUL, which is harmless.
- `command = line + strspn(line, " \t")` skips leading spaces and tabs. This is
  why an indented command still works.
- History expansion happens **before** `history_add()`, so the expanded command is
  what gets stored, not the literal `!!`. This means `history` shows what actually
  ran. If expansion fails (`!999`), `main` `continue`s and the bad line is not
  recorded.
- `parsed == 0` executes; `parsed == 1` (empty) does nothing; `parsed < 0` sets
  `last_status = 2`, the same status bash uses for a syntax error.
- The timing tag goes to **stderr**, so `cmd > file` does not put `[x.x ms]` inside
  the file. `CLOCK_MONOTONIC` is used because it does not jump when the wall clock
  is adjusted.
- `last_status = execute_pipeline(&pipeline)` is what `$?` reads on the next line.

**Viva one-liner.** "`main` is the loop: prompt, read, expand history, record,
parse, execute, time. It owns no parsing or process code; it just calls the right
module."

---

## `src/parser.c`

**Purpose.** Turn one line of text into a `Pipeline`. It splits words and expands
`$VAR`, `${VAR}`, `$?`, and a leading `~` during the same scan. Doing expansion
while scanning keeps the quoting rules correct without a second pass.

**OS concept.** Shell parsing and expansion.

**Key functions.**

| Function | What it does | Watch out for |
|---|---|---|
| `is_space`, `is_operator`, `is_name_start`, `is_name_char` | Character classes. | Operators are `|`, `<`, `>`, `&`. |
| `add_char`, `add_text` | Append to a word buffer with a limit. | `add_char` keeps one byte for the NUL: `*len + 1 >= WORD_MAX`. |
| `copy_name` | Copy a variable name out of the line. | Rejects empty or too-long names. |
| `expand_variable` | Expand `$?`, `${NAME}`, `$NAME`; otherwise keep `$`. | Unknown names expand to an empty string; `$9` stays literal because `9` is not a name start. |
| `copy_operator` | Recognise `>>`, `>`, `<`, `|`, `&`. | `>>` must be checked before `>`. |
| `scan_single_quotes` | Copy until `'`; no expansion. | An unterminated quote runs to the end of the line; we accept it. |
| `scan_double_quotes` | Expand `$`, handle `\"`, `\\`, `\$`; spaces stay. | Other backslashes stay literal. |
| `scan_word` | Read one word, handling quotes, escapes, `$`, and a leading `~`. | `~` only expands at the start of a word, and only to `$HOME` (no `~user`). |
| `tokenize` | Split the line into tokens; operators are their own tokens. | Limit is 320 tokens. |
| `fail` | Zero the pipeline and return -1. | Nothing to free; just prevent half-parsed execution. |
| `add_redirect` | Handle `<`, `>`, `>>` and consume the filename. | A missing or operator filename is a syntax error. |
| `add_argument` | Copy one argument into `words[]` and set the `argv` pointer. | `argc` stops at `MAX_ARGS`; `argv` is always NUL-terminated. |
| `parse_line` | Walk the tokens and fill the `Pipeline`. | `|` checks that the previous stage has an argument; a final empty command is an error. |

**Tricky lines.**

- `word_overflow` is a file-static flag. It is reset at the start of every word.
  If any character would overflow `WORD_MAX`, the parser prints one clear error
  and returns -1 instead of silently truncating the command. If we merely
  truncated, a long path would be executed as a different, shorter path.
- `expand_variable()` handles four cases:
  - `$?` uses `last_status`, formatted with `snprintf`.
  - `${NAME}` reads up to `}`; if there is no closing brace, the `$` is kept
    literally.
  - `$NAME` reads while `is_name_char` is true. An unknown name expands to an
    empty string, not to the literal name.
  - Anything else (`$9`, a trailing `$`) keeps the `$` literally.
- Quotes: single quotes disable everything, including `$` and `\`. Double quotes
  expand `$` and recognise only `\"`, `\\`, and `\$` as escapes. An unterminated
  quote is not an error; the scanner stops at the end of the line.
- `scan_word()` stops at whitespace **or** an operator, which is why `a|b` works
  without spaces.
- `parse_line()` copies the original text into `p->raw` before tokenizing, so
  `jobs` can show the command. In practice `raw` is the expanded command, because
  `main` passes the expanded line.
- `&` sets `p->background` but does not end the command. `echo a & echo b` is
  therefore not two commands; it becomes one command with `b` as an argument. We
  only support `&` at the end, which is what the guide documents.
- `add_redirect()` stores one input and one output target. A second `>` replaces
  the first; a command with both a pipe and `>` writes to the file, because the
  file redirection is applied after the pipe wiring in the executor.
- `fail()` uses `memset(p, 0, sizeof *p)`. There is no heap, so this is a complete
  cleanup.

**Viva one-liner.** "The parser is a single scan that splits words and expands
variables at the same time, so quoting stays correct. Everything lands in fixed
arrays inside the `Pipeline`."

---

## `src/executor.c`

**Purpose.** Turn a `Pipeline` into real processes. It creates the pipes, forks
one child per stage, wires the descriptors, runs the builtin or `execvp`, closes
everything it does not need, and waits or backgrounds the pipeline.

**OS concept.** `fork`/`exec`, pipes, redirection, and waiting.

**Key functions.**

| Function | What it does | Watch out for |
|---|---|---|
| `redirect_to` | Open a file for `>`/`>>` and `dup2` it onto fd 1. | Flags are `O_WRONLY | O_CREAT` plus `O_TRUNC` or `O_APPEND`; mode 0644. |
| `redirect_from` | Open a file and `dup2` it onto fd 0. | `O_RDONLY`. |
| `redirect_stdin_from_null` | Point fd 0 at `/dev/null`. | Used only for the first stage of a background job with no `<`. |
| `close_pipes` | Close both ends of every pipe. | Called in the child and in the parent. |
| `reset_child_signals` | Set `SIGINT`, `SIGTSTP`, `SIGCHLD` back to `SIG_DFL`. | Ignored signals survive `exec`, so this must happen. |
| `setup_child` | Wire the pipes this stage needs, apply file redirection, close the rest. | Pipe first, file second, so a file wins. |
| `run_child_stage` | Run the builtin or `execvp`; on failure print and `_exit(1)`. | `_exit`, not `exit`, to avoid flushing the parent's buffers. |
| `spawn_stages` | Fork one child per stage. | A fork failure breaks the loop; the started count is returned. |
| `status_code` | Map a wait status to an exit code. | Exited → code; signalled → `128 + signal`; stopped → `128 + stop`; else 1. |
| `wait_foreground` | Wait for the exact pids with `WUNTRACED`. | A stopped child keeps its pid and is registered as a stopped job. |
| `execute_pipeline` | The entry point: lone builtin, pipes, fork, close, wait/background. | Background returns 0; foreground returns the last status. |

**Tricky lines.**

- `execute_pipeline()` shortcuts a lone builtin before creating any pipe:
  `cd`, `export`, and `exit` must run in the shell process. If they ran in a
  child, the change would disappear with the child.
- `n` commands need `n - 1` pipes. The loop creates exactly that many.
- `spawn_stages()` forks **all** stages before the parent waits. Waiting stage by
  stage would deadlock as soon as the pipeline moves more than the pipe buffer
  (about 64 KiB). `seq 1 200000 | wc -l` is the test for this.
- The parent closes every pipe after forking. The child closes every pipe after
  `dup2`. A reader only sees EOF when all write ends are gone; one forgotten
  `close()` hangs the pipeline.
- `setup_child()` order matters: pipe connections first, then `<`/`>`/`>>`, then
  `/dev/null` for a background first stage, then close, then reset signals. The
  file comes after the pipe so `cmd > f | next` writes to `f`.
- `_exit(1)` in the child avoids running `atexit` handlers and flushing stdio
  buffers that belong to the parent's copy. `exit()` would be wrong here.
- On a failed `execvp()`, the child prints `strerror(errno)` and, for `ENOENT`,
  also `command not found`. It then leaves with status 1, which is what the
  specification asks for.
- `wait_foreground()` retries on `EINTR` and uses `WUNTRACED`, so Ctrl+Z returns
  from `waitpid` instead of blocking forever. It records the pids of stopped
  stages by calling `jobs_add_stopped()` after the loop; exited stages have 0 in
  the pid array and are skipped by the job table.
- The returned status is the status of the last stage that exited. Normally that
  is the last stage of the pipeline, which is what a shell reports.
- `redirect_stdin_from_null()` prevents a background job from stealing the
  keyboard. It is only applied to the first stage and only when the user did not
  give an explicit `<`.
- One known gap: if `pipe()` fails halfway through the loop, the pipes already
  created are not closed before returning 1. It is rare, but a long-running shell
  should clean them up. We would add a `close_pipes()` on that path.

**Viva one-liner.** "The executor creates `n-1` pipes, forks all `n` children,
wires each child's descriptors, closes every unused end, and then waits or
backgrounds the pipeline. Forking all stages before waiting is what prevents the
pipe-buffer deadlock."

---

## `src/jobs.c`

**Purpose.** Keep the job table and handle the signals that make background jobs
and Ctrl+Z work. It also reaps children from two places so the table does not fill
with zombies.

**OS concept.** Signals and job control.

**Key functions.**

| Function | What it does | Watch out for |
|---|---|---|
| `job_alive` | True if any pid slot is still non-zero. | Used to decide when a job is done. |
| `clear_pid` | Zero one pid; mark the job `JOB_DONE` when the last one goes. | Stopped jobs keep their pids, so they are not cleared. |
| `note_status` | Apply a wait status to a job. | `WIFSTOPPED` sets `JOB_STOPPED` and keeps the pid. |
| `job_with_pid` | Find the job that owns a pid. | Skips `JOB_FREE` and `JOB_DONE`. |
| `poll_pid` | `waitpid(pid, ..., WNOHANG | WUNTRACED)`. | `ECHILD` means someone else reaped it; clear the slot. |
| `on_sigchld` | The `SIGCHLD` handler. | Only async-signal-safe calls; save and restore `errno`. |
| `install_handler` | `sigaction` wrapper. | `SA_RESTART` for handlers, not for `SIG_IGN`. |
| `jobs_init` | Zero the table, install the handlers. | Ignores `SIGINT` and `SIGTSTP`. |
| `claim_slot` | Shared body of the two add functions. | Skips zero pids; returns `NULL` if none are alive. |
| `jobs_add` | Register a background pipeline. | Prints `[id] pid` to stderr. |
| `jobs_add_stopped` | Register a stopped pipeline. | Prints `[id] pid Stopped`. |
| `jobs_reap` | Non-blocking sweep with `waitpid(-1, ...)`. | Catches children the handler does not know. |
| `state_name` | `Running`, `Stopped`, or `Done`. | Display only. |
| `jobs_list` | Print the table and free `JOB_DONE` slots. | `jobs` calls `jobs_reap()` first. |
| `jobs_running_count` | Count `JOB_RUNNING` and `JOB_STOPPED`. | Used by `sysmon`. |
| `find_job` | Find a job by `n`/`%n`, or the newest live job. | Rejects trailing characters and numbers below 1. |
| `resume_job` | Send `SIGCONT` to every live pid. | A stopped process needs this to run again. |
| `exit_code_of` | Wait status to exit code. | Same mapping as `executor.c`. |
| `jobs_fg` | Resume a job and wait on its exact pids. | A second Ctrl+Z leaves it stopped and in the table. |
| `jobs_bg` | Resume a stopped job in place. | An already-running job just prints a message. |

**Tricky lines.**

- The `SIGCHLD` handler must not call `printf`, `malloc`, or anything that is not
  async-signal-safe. It only calls `waitpid()` and edits the table. The main loop
  does the printing. It also saves `errno` at the start and restores it at the
  end, because the handler can run between any two instructions.
- `waitpid(pid, ..., WNOHANG | WUNTRACED)` is used in both the handler and the
  sweep. `WNOHANG` means "do not block"; `WUNTRACED` means "also report a stopped
  child", which is what makes Ctrl+Z visible to the job table.
- After `fork`, a foreground pipeline is not in the job table. While the parent is
  in `wait_foreground()`, the `SIGCHLD` handler ignores those pids because they
  are not tracked. If the pipeline stops, `wait_foreground()` registers it; from
  then on the handler can see it.
- `jobs_fg()` waits on `job->pids[k]`, not `waitpid(-1)`. If another background
  job exits at the same moment, the shell must not use its status for the
  foreground job.
- `jobs_list()` uses the listing itself as the cleanup point: a `JOB_DONE` slot is
  printed once and then marked `JOB_FREE`. That is why `jobs` can show `Done`
  once and then forget it.
- `claim_slot()` increments `next_job_id` before it knows whether any pid is
  alive. In the rare "all pids already reaped" case it frees the slot and returns
  `NULL`, leaving a gap in the numbering. Harmless, but worth knowing if someone
  asks why job numbers can skip.
- The handler and the main loop both edit the table without blocking `SIGCHLD`.
  In a single-threaded shell the window is tiny and the operations are simple, but
  a stricter implementation would wrap the edits in `sigprocmask()`. We list this
  as a limitation.
- `jobs_fg()` does not call `tcsetpgrp()` because the job never left the shell's
  process group. That is the trade-off described in `OS_CONCEPTS.md`.

**Viva one-liner.** "`jobs.c` keeps a fixed table of pipelines and installs the
signal handlers. The handler reaps tracked pids; the main loop sweeps with
`waitpid(-1, ...)` to catch anything else. `fg` and `bg` work by sending
`SIGCONT` and waiting on the job's own pids."

---

## `src/builtins.c`

**Purpose.** Implement the commands that must run inside the shell: `cd`, `pwd`,
`help`, `exit`, `export`, `history`, `jobs`, `fg`, `bg`, and `sysmon`. It also
decides whether a name is a builtin and dispatches to the right function.

**OS concept.** Environment and working directory.

**Key functions.**

| Function | What it does | Watch out for |
|---|---|---|
| `builtin_cd` | `chdir()` to the argument or `$HOME`. | More than one argument is an error; a failed `chdir` prints the path and keeps the shell alive. |
| `builtin_pwd` | `getcwd()` and print. | `PATH_MAX` buffer. |
| `builtin_help` | Print the command list. | `%%n` in the `printf` string prints a literal `%n`. |
| `builtin_exit` | `exit(status)`; the argument is `atoi`. | Does not return. No argument means 0. |
| `valid_var_name` | Check `[A-Za-z_][A-Za-z0-9_]*`. | Empty and digit-first names are rejected. |
| `builtin_export` | Print the environment, report one variable, or `setenv`. | Split on the first `=`; values may contain more `=`. |
| `is_builtin` | Name lookup in a static list. | The list must match `run_builtin`. |
| `run_builtin` | Dispatch. | `history` has three forms; `jobs` reaps before listing; `fg`/`bg` pass an optional argument. |

**Tricky lines.**

- `cd` must be a builtin because `chdir()` changes the calling process. A child's
  `chdir()` would die with the child, and the prompt would not move. The same
  logic applies to `export` and `exit`.
- `builtin_cd()` checks `argc > 2` and refuses. `cd` with no argument uses
  `getenv("HOME")`; if `HOME` is unset, it reports that instead of crashing.
- `builtin_export()` with no arguments walks `extern char **environ` and prints
  every `NAME=value`. With `export NAME` it prints the current value or says it is
  not set. With `export NAME=value` it validates the name and calls
  `setenv(name, value, 1)`. The `1` means overwrite an existing value.
- `export` splits on the first `=`. `export A=b=c` sets `A` to `b=c`, which is
  what a user expects. A name longer than 127 characters is rejected with a clear
  message.
- `run_builtin()` calls `jobs_reap()` before `jobs_list()` so a job that finished
  a moment ago is shown as `Done` rather than `Running`.
- `history -t` is checked before the generic search, so `-t` is not treated as a
  search pattern.
- `builtin_help()` uses `%%n` because the string goes through `printf`; a single
  `%n` would be a format directive, not text.
- `exit` calls `exit()`, not `_exit()`. In the shell that is what we want: it
  flushes and terminates. If `exit` appears in a pipeline, it runs in the child
  and ends only the child.

**Viva one-liner.** "Builtins are the commands that need the shell's own state.
`cd` and `export` change the shell process; `exit` ends it. Everything else is
dispatched from `run_builtin()`."

---

## `src/history.c`

**Purpose.** Keep the last 100 commands in memory, append a timestamped log to
`~/.mysh_history`, and expand `!!` and `!n`.

**OS concept.** Persistent state.

**Key functions.**

| Function | What it does | Watch out for |
|---|---|---|
| `history_path` | Build `$HOME/.mysh_history` in a static buffer. | Returns `NULL` if `HOME` is unset. |
| `remember` | Add to the in-memory array only. | Empty and consecutive duplicates are ignored; when full, the oldest entry is dropped with `memmove`. |
| `history_init` | Load the file at startup. | Strips the `<epoch>\t` prefix; a line without one still loads. |
| `history_add` | Add to memory and append to the file. | Whitespace-only lines are ignored; if the file cannot be opened, memory still works. |
| `history_print` | Print `1..N`. | `(history is empty)` when there is nothing. |
| `history_print_timed` | Print the file with `localtime` + `strftime`. | Lines without a timestamp print `(no timestamp)`. |
| `history_search` | Substring search, case-sensitive. | `(no match)` when nothing matches. |
| `history_expand` | Expand `!!` / `!n` into the caller's buffer. | `1` expanded, `0` copied unchanged, `-1` event not found. |

**Tricky lines.**

- The in-memory list is a fixed array that drops the oldest entry by shifting:
  when `count` reaches `HISTORY_MAX`, the first entry is overwritten by shifting
  entries 1..99 down one slot, and `count` is decremented before the new entry is
  added. This keeps
  the numbering simple: `history` always shows `1..N`, and `!n` always means the
  nth line of the most recent listing.
- `remember()` suppresses a command that is identical to the immediately previous
  one. Typing `ls` twice in a row stores it once. This is our choice, not a
  universal shell rule.
- `history_init()` strips the timestamp only when the line starts with a digit and
  contains a tab. An old file without timestamps therefore still loads: the check
  fails and the whole line is used as the command.
- `history_add()` checks for visible characters, not just `line[0]`. A line of
  spaces is not stored.
- `history_add()` appends immediately with `fprintf(f, "%ld\t%s\n", ...)`. If the
  file cannot be opened, it silently falls back to memory-only history; the shell
  keeps working.
- `history_expand()` only treats `!` as an event designator at the start of the
  line. `!!` uses `count` (the newest entry). `!n` parses digits with `strtol`;
  `!-1` and `!abc` are not designators, so the line is copied unchanged.
- The check after the designator is important: `!!foo` is not an event, so it is
  left alone. Only end-of-line, whitespace, or an operator (`|<>;&`) may follow.
- `!0` and `!999` are out of range. The function prints `event not found`, writes
  an empty string to `out`, and returns -1, so `main` skips the line and does not
  add it to history.
- `history_print_timed()` reads the file, not the in-memory array, because the
  timestamps only exist in the file.
- The file is created by `fopen(path, "a")`, so its permissions come from the
  umask (usually 0644). A stricter shell would create it with 0600 so other users
  cannot read your commands. We note this as a limitation.
- There is no file locking. Two shells writing at the same time could interleave
  lines, but each `fprintf` is a single short write, so in practice it is rare.

**Viva one-liner.** "History is a fixed 100-entry array plus an append-only file.
The file stores an epoch timestamp and a tab before each command; on load we strip
that prefix so `!n` numbering stays simple."

---

## `src/sysmon.c`

**Purpose.** Build the live system report from `/proc`: uptime, load average, CPU
usage, memory, the background-job count, and a table of this shell's children.

**OS concept.** The `/proc` virtual filesystem and CPU accounting.

**Key functions.**

| Function | What it does | Watch out for |
|---|---|---|
| `memory_line` | Print one memory value in MB. | A negative value means "unknown", not zero. |
| `read_memory` | Read `MemTotal`, `MemFree`, `MemAvailable` from `/proc/meminfo`. | Initialise to -1 so a missing key is visible. |
| `read_cpu_ticks` | Read the first `cpu` line of `/proc/stat`. | Sum the first eight fields; idle = field 3 + field 4 (`idle` + `iowait`). |
| `print_cpu` | Take two samples 200 ms apart and print the busy share. | Guard `total2 <= total1`; clamp 0..100. |
| `parse_stat` | Parse `/proc/<pid>/stat`. | Find the **last** `)`, then parse fields 3, 4, 14, 15, 24. |
| `read_proc_stat` | Read and parse one `/proc/<pid>/stat`. | The process can disappear between `readdir` and `fopen`; return -1. |
| `print_child_row` | Print pid, state, CPU seconds, RSS MB, command. | `utime + stime` is in clock ticks; divide by `sysconf(_SC_CLK_TCK)`. |
| `print_children` | Walk `/proc` and print direct children of the shell. | Only numeric directory names; skip failed reads. |
| `run_sysmon` | Put the whole report together. | Call `jobs_reap()` first for an accurate job count. |

**Tricky lines.**

- `/proc` is not on disk. `fopen()` and `fgets()` are really asking the kernel to
  format the current values, so the report is a snapshot, not a cached file.
- `/proc/stat` counters are cumulative since boot. `print_cpu()` reads them twice
  with a 200 ms `nanosleep` in between, then computes
  `(Δtotal - Δidle) / Δtotal * 100`. If `Δtotal` is zero, it prints `unknown`
  instead of dividing by zero. That guard was added after a real `nan` bug.
- The `cpu` line fields are `user nice system idle iowait irq softirq steal guest
  guest_nice`. We sum fields 0..7 only. `guest` is already included in `user`, and
  `guest_nice` in `nice`; adding them would count the same time twice.
- The command name in `/proc/<pid>/stat` is inside parentheses and may contain
  spaces or parentheses. `strchr(buf, '(')` finds the opening one;
  `strrchr(buf, ')')` finds the **last** closing one. Parsing after the last `)`
  keeps names like `(foo) bar` intact. Searching for the first `)` would break.
- After the last `)`, the first token is field 3 (`state`), then field 4 (`ppid`),
  and so on. The code starts `field = 3` and increments per token. `utime` is 14,
  `stime` is 15, `rss` is 24. `rss` is in pages, so it is multiplied by
  `sysconf(_SC_PAGESIZE)` and divided by 1 MiB.
- A process can exit between `readdir()` and `fopen()`; that is normal, not an
  error. `read_proc_stat()` returns -1 and the walk skips it.
- `print_children()` only prints processes whose `ppid` is this shell. A pipeline
  has several stages, but they are all direct children of the shell, so all of
  them appear.
- `run_sysmon()` casts uptime seconds to `long` and formats hours/minutes/seconds.
  Load average is read with `fscanf`; a parse failure falls back to all zeros
  rather than printing garbage.
- On a system without `/proc`, the individual readers fail and the report prints
  `unknown` or an error, but the shell itself keeps working. The rest of `mysh`
  does not depend on `/proc`.

**Viva one-liner.** "`sysmon` is a set of small `/proc` readers. CPU percentage
comes from two samples of cumulative counters; the child table comes from walking
`/proc` and keeping entries whose parent is this shell."

---

## `tests/run_tests.sh`

**Purpose.** A Bash end-to-end suite. Every check starts the real `./mysh` binary,
feeds it a script on stdin, and compares the captured output. It never calls a
parser function directly; it tests the program the user actually runs.

**OS concept.** End-to-end testing of process behaviour.

**Key functions.**

| Function | What it does |
|---|---|
| `cleanup` | Remove the temporary directory on exit. |
| `pass`, `skip`, `fail` | Update the counters and print one line per check. |
| `strip_prompts` | Remove ANSI colour, the `[x.x ms]` tag, and the `mysh:/path$ ` prompt before comparing. |
| `run_shell` | Run the binary with one script on stdin, under `timeout 10`, and capture stdout+stderr. |
| `assert_contains` | The output contains a literal string. |
| `assert_not_contains` | The output does not contain a literal string. |
| `assert_line` | The output contains an exact line. |
| `assert_eq` | Two strings are equal (used for `$?` and counts). |
| `assert_file_contains` | A file exists and contains a string. |
| `section` | Print a section heading. |

**How it is organised.** The sections are startup, word splitting and quotes,
builtins, redirection, pipes, syntax errors, background jobs, `fg`/`bg`, exec
failure and status, zombie reaping and Ctrl+C, history, and prompt/timing.

| Section | Checks |
|---|---:|
| Startup and prompt | 5 |
| Word splitting and quotes | 6 |
| Builtins | 11 |
| Redirection | 8 |
| Pipes | 6 |
| Syntax errors | 4 |
| Background jobs and `sysmon` | 8 |
| `fg` and `bg` | 6 |
| Exec failure and status | 4 |
| Zombie reaping and Ctrl+C | 3 |
| History | 10 |
| Prompt and timing | 2 |
| **Total** | **73** |

**Tricky lines.**

- `set -u` catches unset variables, but the script does **not** use `set -e`.
  A failing check should be counted and the suite should continue, not abort on
  the first failure.
- `HOME` points at a temporary directory, so a test never touches the real
  `~/.mysh_history`. The history tests switch `HOME` again to isolate themselves.
- `run_shell()` merges stdout and stderr (`2>&1`) because the timing tag and some
  errors are printed to stderr. `strip_prompts()` removes the colour, the timing
  tag, and the prompt so that comparisons are stable.
- `timeout 10` turns a hang into a failed check instead of a stuck test run.
- The background-job test writes to a file rather than using command substitution.
  A background child inherits stdout, and a command substitution would wait for
  that child to close the pipe, making the test look like a hang.
- The "returns immediately" check measures wall time with `date +%s%N` and
  requires under 900 ms for `sleep 3 &`. If the shell waited, the test would take
  three seconds or hit the one-second `timeout`.
- The signal tests use a FIFO. The shell reads its stdin from the FIFO, the test
  sends a signal to the child, and then writes the next command. This keeps the
  shell alive while the test manipulates its child.
- `pgrep -P "$SHELL_PID" sleep` finds the foreground child. `ps -o stat=` checks
  the first character: `T` means stopped, `Z` means zombie.
- The container skip is deliberate. POSIX discards `SIGTSTP` for a process in an
  orphaned process group, which is what a container without a controlling
  terminal gives the test. If the child never stopped, the property is not
  testable, so the script prints `skip` instead of `fail`. That is why the
  container run is 70/0/3 while a real terminal is 73/0/0.
- `grep -c` exits 1 when the count is zero, so the script uses `|| true` on those
  lines. Without it, `set -u` is fine but the command substitution would still
  carry a non-zero status.
- The history-file test checks for a ten-digit epoch followed by a real tab
  (`'^[0-9]{10}	'`). That is the exact format `history_add()` writes.
- `kill -9` in the cleanup paths makes sure a stuck test child does not survive
  the suite.

**Viva one-liner.** "The suite starts the real binary for every check, strips the
prompt and timing noise, and compares output. The signal tests use a FIFO so the
shell stays alive while we stop or interrupt its child."

---

## `Makefile`

**Purpose.** Build `./mysh`, run the tests, and provide a few helper targets.

**OS concept.** Build automation and process tooling (not a kernel concept, but
part of how the project is reproduced).

**Targets.**

| Target | What it does |
|---|---|
| `all` / default | Build `./mysh` from every `src/*.c`. |
| `run` | Build and start the shell. |
| `test` | Build and run `tests/run_tests.sh`. |
| `debug` | Build `./mysh-debug` with AddressSanitizer and UBSan. |
| `valgrind` | Run `./mysh` under Valgrind. |
| `install` | Copy the binary to `$(DESTDIR)$(PREFIX)/bin`. |
| `uninstall` | Remove the installed binary. |
| `clean` | Remove objects, `mysh`, and `mysh-debug`. |

**Tricky lines.**

- `CC ?= cc` and `CFLAGS ?=` let a user override the compiler and flags from the
  environment. The defaults are `-std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra
  -g`, which is why the build is warning-free.
- `SRC := $(wildcard src/*.c)` and `OBJ := $(SRC:.c=.o)` mean a new source file is
  picked up automatically. There is no list to maintain.
- The pattern rule is `src/%.o: src/%.c $(HEADERS)`. Every object depends on every
  header. That rebuilds more than strictly necessary, but it is simple and it
  never misses a dependency. With eight source files the extra work is tiny.
- `debug` compiles all sources in one command into `mysh-debug`. It does not touch
  `./mysh`, so `make test` still tests the normal build. The sanitizer binary is
  a separate artifact on purpose.
- `valgrind` uses `--child-silent-after-fork=yes` so the output is about the shell,
  not about every child it forks.
- `install` uses `install -d` for the directory and `install -m 0755` for the
  binary, and honours `DESTDIR` and `PREFIX`. `uninstall` removes it.
- `clean` removes both binaries and every object. `make` after `make clean` is the
  fresh-build check we use before tagging.
- `.PHONY` lists the targets that are not files, so a file named `test` cannot
  confuse make.

**Viva one-liner.** "The Makefile builds every `src/*.c`, makes every object depend
on every header, and keeps the sanitizer build in a separate binary so the normal
test run is unaffected."

---

## If you only revise one thing

Follow one command through the code:

```text
ls -l | grep .c | wc -l
```

1. `main.c` reads the line and calls `history_expand()` and `history_add()`.
2. `parser.c` tokenizes it into three commands and two `|` tokens, and fills
   `Pipeline.cmds[0..2]`.
3. `executor.c` creates two pipes, forks three children, and gives each child its
   two descriptor ends.
4. Each child closes every other pipe end and calls `execvp()`.
5. The parent closes all pipe ends and calls `wait_foreground()`.
6. `wait_foreground()` converts each wait status to an exit code; the last one
   becomes `last_status`, which `$?` will print.
7. `jobs.c` is involved only if a child stops or the pipeline was backgrounded.

If you can narrate those seven steps and name the function at each one, you are
ready for the viva.
