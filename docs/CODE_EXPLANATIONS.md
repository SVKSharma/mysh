<!--
  SKELETON — the team must write the prose in this file.

  Fill in every TODO in your own words. The course rule is that you must be
  able to explain any line in the viva; a filled-in template you did not write
  is worse than an empty one. Function names and ownership are already here.
-->

# Code Explanations

This file explains every source file: its purpose, its key functions, the lines
that are easy to get wrong, the OS concept it shows, and who is responsible for
it.

## Ownership

| File | Owner | Reviewer |
|---|---|---|
| `include/shell.h` | Showvik | <!-- TODO --> |
| `include/parser.h` | Showvik | <!-- TODO --> |
| `include/executor.h` | Showvik | <!-- TODO --> |
| `include/jobs.h` | Showvik | <!-- TODO --> |
| `include/builtins.h` | Nihal | <!-- TODO --> |
| `include/history.h` | Nihal | <!-- TODO --> |
| `include/sysmon.h` | Raisa | <!-- TODO --> |
| `src/main.c` | Showvik | <!-- TODO --> |
| `src/parser.c` | Showvik | <!-- TODO --> |
| `src/executor.c` | Showvik | <!-- TODO --> |
| `src/jobs.c` | Showvik | <!-- TODO --> |
| `src/builtins.c` | Nihal | <!-- TODO --> |
| `src/history.c` | Nihal | <!-- TODO --> |
| `src/sysmon.c` | Raisa | <!-- TODO --> |
| `tests/run_tests.sh` | Raisa | <!-- TODO --> |
| `Makefile` | Showvik | <!-- TODO --> |

For each file, answer **Purpose / Key functions / Tricky lines / OS concept /
Who wrote / Who reviewed / AI helped**. AI involvement is recorded in
[`docs/AI_USAGE_LOG.md`](AI_USAGE_LOG.md).

---

## `include/shell.h`

**Purpose:** <!-- TODO -->
**OS concept:** <!-- TODO -->
**Who wrote:** Showvik · **Reviewed by:** <!-- TODO --> · **AI helped:** yes

Contains: the limits (`MAX_ARGS`, `MAX_STAGES`, `MAX_JOBS`, `LINE_MAX_LEN`,
`WORD_MAX`, `HISTORY_MAX`, `JOB_CMDLEN`), `Command`, `Pipeline`, and
`extern int last_status`.

**Tricky lines:** <!-- TODO: why argv points into words; why a Pipeline must never be copied -->

---

## `include/parser.h`

**Purpose:** <!-- TODO -->
**OS concept:** <!-- TODO -->
**Who wrote:** Showvik · **Reviewed by:** <!-- TODO --> · **AI helped:** no

Declares: `int parse_line(const char *line, Pipeline *p)` and its return values.

**Tricky lines:** <!-- TODO -->

---

## `include/executor.h`

**Purpose:** <!-- TODO -->
**OS concept:** <!-- TODO -->
**Who wrote:** Showvik · **Reviewed by:** <!-- TODO --> · **AI helped:** no

Declares: `int execute_pipeline(Pipeline *p)`.

**Tricky lines:** <!-- TODO -->

---

## `include/jobs.h`

**Purpose:** <!-- TODO -->
**OS concept:** <!-- TODO -->
**Who wrote:** Showvik · **Reviewed by:** <!-- TODO --> · **AI helped:** no

Defines: `JOB_FREE`, `JOB_RUNNING`, `JOB_STOPPED`, `JOB_DONE`, `Job`, and the job
API (`jobs_init`, `jobs_add`, `jobs_add_stopped`, `jobs_reap`, `jobs_list`,
`jobs_running_count`, `jobs_fg`, `jobs_bg`).

**Tricky lines:** <!-- TODO: why one Job holds every pid of a pipeline -->

---

## `include/builtins.h`

**Purpose:** <!-- TODO -->
**OS concept:** <!-- TODO -->
**Who wrote:** Nihal · **Reviewed by:** <!-- TODO --> · **AI helped:** no

Declares: `int is_builtin(const char *name)` and `int run_builtin(Command *c)`.

**Tricky lines:** <!-- TODO -->

---

## `include/history.h`

**Purpose:** <!-- TODO -->
**OS concept:** <!-- TODO -->
**Who wrote:** Nihal · **Reviewed by:** <!-- TODO --> · **AI helped:** no

Declares: `history_init`, `history_add`, `history_print`, `history_print_timed`,
`history_search`, `history_expand`.

**Tricky lines:** <!-- TODO -->

---

## `include/sysmon.h`

**Purpose:** <!-- TODO -->
**OS concept:** <!-- TODO -->
**Who wrote:** Raisa · **Reviewed by:** <!-- TODO --> · **AI helped:** no

Declares: `int run_sysmon(void)`.

**Tricky lines:** <!-- TODO -->

---

## `src/main.c`

**Purpose:** <!-- TODO -->
**OS concept:** <!-- TODO -->
**Who wrote:** Showvik · **Reviewed by:** <!-- TODO --> · **AI helped:** no

| Function | What it does | Inputs / outputs |
|---|---|---|
| `print_prompt` | <!-- TODO --> | <!-- TODO --> |
| `elapsed_ms` | <!-- TODO --> | <!-- TODO --> |
| `main` | <!-- TODO --> | <!-- TODO --> |

**Tricky lines:** <!-- TODO: setvbuf, EOF vs EINTR, stderr timing, CLOCK_MONOTONIC -->

---

## `src/parser.c`

**Purpose:** <!-- TODO -->
**OS concept:** <!-- TODO -->
**Who wrote:** Showvik · **Reviewed by:** <!-- TODO --> · **AI helped:** yes

| Function | What it does | Inputs / outputs |
|---|---|---|
| `is_space`, `is_operator`, `is_name_start`, `is_name_char` | <!-- TODO --> | <!-- TODO --> |
| `add_char`, `add_text` | <!-- TODO --> | <!-- TODO --> |
| `copy_name` | <!-- TODO --> | <!-- TODO --> |
| `expand_variable` | <!-- TODO --> | <!-- TODO --> |
| `copy_operator` | <!-- TODO --> | <!-- TODO --> |
| `scan_single_quotes`, `scan_double_quotes` | <!-- TODO --> | <!-- TODO --> |
| `scan_word` | <!-- TODO --> | <!-- TODO --> |
| `tokenize` | <!-- TODO --> | <!-- TODO --> |
| `fail` | <!-- TODO --> | <!-- TODO --> |
| `add_redirect`, `add_argument` | <!-- TODO --> | <!-- TODO --> |
| `parse_line` | <!-- TODO --> | <!-- TODO --> |

**Tricky lines:** <!-- TODO: word_overflow, leading ~, $9 stays literal, operator tokens, memset on error -->

---

## `src/executor.c`

**Purpose:** <!-- TODO -->
**OS concept:** <!-- TODO -->
**Who wrote:** Showvik · **Reviewed by:** <!-- TODO --> · **AI helped:** yes

| Function | What it does | Inputs / outputs |
|---|---|---|
| `redirect_to`, `redirect_from` | <!-- TODO --> | <!-- TODO --> |
| `redirect_stdin_from_null` | <!-- TODO --> | <!-- TODO --> |
| `close_pipes` | <!-- TODO --> | <!-- TODO --> |
| `reset_child_signals` | <!-- TODO --> | <!-- TODO --> |
| `setup_child` | <!-- TODO --> | <!-- TODO --> |
| `run_child_stage` | <!-- TODO --> | <!-- TODO --> |
| `spawn_stages` | <!-- TODO --> | <!-- TODO --> |
| `status_code` | <!-- TODO --> | <!-- TODO --> |
| `wait_foreground` | <!-- TODO --> | <!-- TODO --> |
| `execute_pipeline` | <!-- TODO --> | <!-- TODO --> |

**Tricky lines:** <!-- TODO: fork before wait, closing both pipe ends, file-redirect order, _exit vs exit, EINTR retry -->

---

## `src/jobs.c`

**Purpose:** <!-- TODO -->
**OS concept:** <!-- TODO -->
**Who wrote:** Showvik · **Reviewed by:** <!-- TODO --> · **AI helped:** yes

| Function | What it does | Inputs / outputs |
|---|---|---|
| `job_alive`, `clear_pid` | <!-- TODO --> | <!-- TODO --> |
| `note_status` | <!-- TODO --> | <!-- TODO --> |
| `job_with_pid`, `poll_pid` | <!-- TODO --> | <!-- TODO --> |
| `on_sigchld` | <!-- TODO --> | <!-- TODO --> |
| `install_handler` | <!-- TODO --> | <!-- TODO --> |
| `jobs_init` | <!-- TODO --> | <!-- TODO --> |
| `claim_slot` | <!-- TODO --> | <!-- TODO --> |
| `jobs_add`, `jobs_add_stopped` | <!-- TODO --> | <!-- TODO --> |
| `jobs_reap`, `state_name`, `jobs_list`, `jobs_running_count` | <!-- TODO --> | <!-- TODO --> |
| `find_job`, `resume_job`, `exit_code_of` | <!-- TODO --> | <!-- TODO --> |
| `jobs_fg`, `jobs_bg` | <!-- TODO --> | <!-- TODO --> |

**Tricky lines:** <!-- TODO: async-signal-safe handler, save/restore errno, WNOHANG|WUNTRACED, SIGCONT, wait on specific pids -->

---

## `src/builtins.c`

**Purpose:** <!-- TODO -->
**OS concept:** <!-- TODO -->
**Who wrote:** Nihal · **Reviewed by:** <!-- TODO --> · **AI helped:** yes

| Function | What it does | Inputs / outputs |
|---|---|---|
| `builtin_cd` | <!-- TODO --> | <!-- TODO --> |
| `builtin_pwd` | <!-- TODO --> | <!-- TODO --> |
| `builtin_help` | <!-- TODO --> | <!-- TODO --> |
| `builtin_exit` | <!-- TODO --> | <!-- TODO --> |
| `valid_var_name` | <!-- TODO --> | <!-- TODO --> |
| `builtin_export` | <!-- TODO --> | <!-- TODO --> |
| `is_builtin` | <!-- TODO --> | <!-- TODO --> |
| `run_builtin` | <!-- TODO --> | <!-- TODO --> |

**Tricky lines:** <!-- TODO: why builtins run in the shell, why exit() is correct here, %%n in printf -->

---

## `src/history.c`

**Purpose:** <!-- TODO -->
**OS concept:** <!-- TODO -->
**Who wrote:** Nihal · **Reviewed by:** <!-- TODO --> · **AI helped:** yes

| Function | What it does | Inputs / outputs |
|---|---|---|
| `history_path` | <!-- TODO --> | <!-- TODO --> |
| `remember` | <!-- TODO --> | <!-- TODO --> |
| `history_init` | <!-- TODO --> | <!-- TODO --> |
| `history_add` | <!-- TODO --> | <!-- TODO --> |
| `history_print`, `history_print_timed` | <!-- TODO --> | <!-- TODO --> |
| `history_search` | <!-- TODO --> | <!-- TODO --> |
| `history_expand` | <!-- TODO --> | <!-- TODO --> |

**Tricky lines:** <!-- TODO: epoch prefix, memmove when full, duplicate suppression, !n range check -->

---

## `src/sysmon.c`

**Purpose:** <!-- TODO -->
**OS concept:** <!-- TODO -->
**Who wrote:** Raisa · **Reviewed by:** <!-- TODO --> · **AI helped:** yes

| Function | What it does | Inputs / outputs |
|---|---|---|
| `memory_line`, `read_memory` | <!-- TODO --> | <!-- TODO --> |
| `read_cpu_ticks` | <!-- TODO --> | <!-- TODO --> |
| `print_cpu` | <!-- TODO --> | <!-- TODO --> |
| `parse_stat` | <!-- TODO --> | <!-- TODO --> |
| `read_proc_stat` | <!-- TODO --> | <!-- TODO --> |
| `print_child_row` | <!-- TODO --> | <!-- TODO --> |
| `print_children` | <!-- TODO --> | <!-- TODO --> |
| `run_sysmon` | <!-- TODO --> | <!-- TODO --> |

**Tricky lines:** <!-- TODO: last ')' in comm, field numbers, guest/guest_nice, zero delta, process disappearing mid-walk -->

---

## `tests/run_tests.sh`

**Purpose:** <!-- TODO -->
**OS concept:** <!-- TODO -->
**Who wrote:** Raisa · **Reviewed by:** <!-- TODO --> · **AI helped:** yes

| Function | What it does | Inputs / outputs |
|---|---|---|
| `cleanup` | <!-- TODO --> | <!-- TODO --> |
| `pass`, `skip`, `fail` | <!-- TODO --> | <!-- TODO --> |
| `strip_prompts` | <!-- TODO --> | <!-- TODO --> |
| `run_shell` | <!-- TODO --> | <!-- TODO --> |
| `assert_contains`, `assert_not_contains` | <!-- TODO --> | <!-- TODO --> |
| `assert_line`, `assert_eq`, `assert_file_contains` | <!-- TODO --> | <!-- TODO --> |
| `section` | <!-- TODO --> | <!-- TODO --> |

**Tricky lines:** <!-- TODO: temporary HOME, timeout, FIFO signal tests, explicit skip -->

---

## `Makefile`

**Purpose:** <!-- TODO -->
**OS concept:** <!-- TODO -->
**Who wrote:** Showvik · **Reviewed by:** <!-- TODO --> · **AI helped:** yes

Targets: `all`, `run`, `test`, `debug`, `valgrind`, `install`, `uninstall`,
`clean`.

**Tricky lines:** <!-- TODO: wildcard sources, every object depends on every header, why debug is a separate binary -->
