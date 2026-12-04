# Week 2 progress report

**Dates:** Mon 23 – Wed 25 November 2026
**Goal:** MVP — run commands, pipes, background jobs, history and the first builtins

## Done

| Commit | Author | Work |
|---|---|---|
| `8e1afb5` | Showvik | executor: fork each stage and wire up the pipes |
| `8ba6343` | Showvik | executor: wait for children, catch Ctrl+Z |
| `bb0d395` | Showvik | `execute_pipeline`; lone builtins stay in the shell |
| `fd1e2be` | Showvik | jobs: start the job table |
| `7c7c0c8` | Showvik | jobs: clear finished pids, keep stopped ones |
| `3229924` | Showvik | jobs: `SIGCHLD` handler, ignore `SIGINT` / `SIGTSTP` |
| `9416fab` | Showvik | jobs: background jobs and reaping |
| `0c3473d` | Showvik | jobs: the `jobs` command |
| `2d6852a` | Nihal | history: decide where the file lives |
| `a7516c3` | Nihal | history: fixed in-memory array |
| `4a7d141` | Nihal | history: append to the file and print |
| `af82c43` | Nihal | history: `history <text>` search |
| `8cf011f` | Nihal | history: `!!` and `!n` |
| `850db7b` | Nihal | builtins: `cd` and `pwd` |
| `54a7e77` | Nihal | builtins: help text and `exit` |

Total: **15 commits**. This is the MVP: external commands, pipes, redirection,
background jobs and history all run end to end.

## What worked

- Forking every pipeline stage before any `waitpid` avoided the pipe-buffer
  deadlock.
- Keeping `cd`, `export`, `exit` and `history` in the shell process made the
  state model simple.

## What was hard

- Signals: the shell must ignore `SIGINT`/`SIGTSTP` because the terminal signals
  the whole process group, but children must reset them before `exec`.
- Reaping: the `SIGCHLD` handler and the `waitpid(WNOHANG)` sweep had to agree
  on the same job table.

## Next week

`sysmon`, `export`, the REPL link, and the first version of the test harness.
