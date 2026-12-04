<!--
  SKELETON — the team must write the prose in this file.

  The course rule is that explanations and viva answers must be in your own
  words. The headings and the "where to look" pointers are here so you do not
  have to invent a structure. Replace every TODO with your own explanation,
  then delete the comments.
-->

# OS Concepts

For each concept below, answer in this order:

1. **Definition** — what it is, in one or two sentences.
2. **Why the OS needs it** — what would break without it.
3. **Algorithm / steps** — the order of system calls.
4. **Example** — a concrete command or tiny scenario.
5. **How `mysh` models it** — name the file and function.
6. **Real Linux example** — how the real kernel/OS does the same thing.

---

## 1. Process creation and program loading (`fork`, `exec`)

**Where to look:** `src/executor.c` (`spawn_stages`, `run_child_stage`), `src/main.c`.

- Definition: <!-- TODO -->
- Why the OS needs it: <!-- TODO -->
- Algorithm / steps: <!-- TODO -->
- Example: <!-- TODO -->
- How `mysh` models it: <!-- TODO -->
- Real Linux example: <!-- TODO -->

**Viva check:** what does `fork()` return in the parent and in the child, and why
does the child call `execvp()` immediately?

---

## 2. Process termination, zombies, orphans and reaping (`waitpid`, `SIGCHLD`)

**Where to look:** `src/executor.c` (`wait_foreground`, `status_code`),
`src/jobs.c` (`on_sigchld`, `jobs_reap`).

- Definition: <!-- TODO -->
- Why the OS needs it: <!-- TODO -->
- Algorithm / steps: <!-- TODO -->
- Example: <!-- TODO -->
- How `mysh` models it: <!-- TODO -->
- Real Linux example: <!-- TODO -->

**Viva check:** zombie vs orphan; why the shell reaps in two places.

---

## 3. File descriptors and redirection (`open`, `dup2`, `close`)

**Where to look:** `src/executor.c` (`redirect_to`, `redirect_from`,
`setup_child`), `include/shell.h` (`Command.infile`, `outfile`, `append`).

- Definition: <!-- TODO -->
- Why the OS needs it: <!-- TODO -->
- Algorithm / steps: <!-- TODO -->
- Example: <!-- TODO -->
- How `mysh` models it: <!-- TODO -->
- Real Linux example: <!-- TODO -->

**Viva check:** why redirection happens in the child, and what `dup2(fd, 1)` does
to the old descriptor 1.

---

## 4. Inter-process communication with pipes (`pipe`, `dup2`)

**Where to look:** `src/executor.c` (`execute_pipeline`, `close_pipes`).

- Definition: <!-- TODO -->
- Why the OS needs it: <!-- TODO -->
- Algorithm / steps: <!-- TODO -->
- Example: <!-- TODO -->
- How `mysh` models it: <!-- TODO -->
- Real Linux example: <!-- TODO -->

**Viva check:** why `n` stages need `n - 1` pipes, and why every unused end must
be closed.

---

## 5. Signals (`SIGINT`, `SIGTSTP`, `SIGCHLD`, `SIGCONT`)

**Where to look:** `src/jobs.c` (`install_handler`, `on_sigchld`, `resume_job`),
`src/executor.c` (`reset_child_signals`).

- Definition: <!-- TODO -->
- Why the OS needs it: <!-- TODO -->
- Algorithm / steps: <!-- TODO -->
- Example: <!-- TODO -->
- How `mysh` models it: <!-- TODO -->
- Real Linux example: <!-- TODO -->

**Viva check:** why the shell ignores `SIGINT`/`SIGTSTP` and why the child resets
them before `exec`.

---

## 6. Job control and process groups

**Where to look:** `src/jobs.c` (`jobs_add`, `jobs_add_stopped`, `jobs_fg`,
`jobs_bg`), `include/jobs.h` (`Job`).

- Definition: <!-- TODO -->
- Why the OS needs it: <!-- TODO -->
- Algorithm / steps: <!-- TODO -->
- Example: <!-- TODO -->
- How `mysh` models it: <!-- TODO -->
- Real Linux example: <!-- TODO -->

**Viva check:** why `mysh` does not call `setpgid`/`tcsetpgrp`, and what that
trade-off costs.

---

## 7. Environment and the working directory (`chdir`, `getcwd`, `setenv`, `getenv`)

**Where to look:** `src/builtins.c` (`builtin_cd`, `builtin_pwd`,
`builtin_export`), `src/parser.c` (`expand_variable`).

- Definition: <!-- TODO -->
- Why the OS needs it: <!-- TODO -->
- Algorithm / steps: <!-- TODO -->
- Example: <!-- TODO -->
- How `mysh` models it: <!-- TODO -->
- Real Linux example: <!-- TODO -->

**Viva check:** why `cd` and `export` must be builtins.

---

## 8. The `/proc` virtual filesystem and CPU usage

**Where to look:** `src/sysmon.c` (`read_memory`, `read_cpu_ticks`,
`parse_stat`, `print_children`).

- Definition: <!-- TODO -->
- Why the OS needs it: <!-- TODO -->
- Algorithm / steps: <!-- TODO -->
- Example: <!-- TODO -->
- How `mysh` models it: <!-- TODO -->
- Real Linux example: <!-- TODO -->

**Viva check:** why `/proc` files are not on disk; why CPU% needs two samples;
why `guest`/`guest_nice` are excluded from the total.

---

## 9. Persistent state (history file)

**Where to look:** `src/history.c` (`history_path`, `history_init`,
`history_add`, `history_print_timed`).

- Definition: <!-- TODO -->
- Why the OS needs it: <!-- TODO -->
- Algorithm / steps: <!-- TODO -->
- Example: <!-- TODO -->
- How `mysh` models it: <!-- TODO -->
- Real Linux example: <!-- TODO -->

**Viva check:** why the file stores `<epoch>\t<command>` and why the timestamp is
stripped when the file is loaded.
