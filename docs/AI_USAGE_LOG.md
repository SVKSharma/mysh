# AI Usage Log

**Project:** Advanced Mini Shell with Live Process Monitor (`mysh`)
**Course:** CSE 322 Operating System Lab · Metropolitan University, Sylhet
**Team:** Nigersaurus

| Member | Student ID |
|---|---|
| Showvik Sharma | 242-115-235 |
| Fardin Mahtab Nihal Khan | 242-115-206 |
| Maisha Farjana Raisa | 242-115-238 |

**Last updated:** 5 December 2026

> This is the AI usage disclosure for the submitted project. It is kept inside
> the repository as `docs/AI_USAGE_LOG.md`, as the course requires.

---

## 1. Where AI was used

We used a coding assistant (an AI agent running in the terminal) as a pair
programmer and reviewer. It did not replace the design work: the architecture,
the module split, the limits and every design decision were chosen by us and
are recorded in the design document. The assistant was used to:

| Area | How AI helped | Who reviewed it |
| --- | --- | --- |
| `include/shell.h`, `Makefile` | Drafted the header comments and the four-rule Makefile from our spec | Showvik |
| `src/parser.c` | Helped structure the quoting/expansion scanner and the overflow checks | Showvik |
| `src/executor.c` | Reviewed the fork/pipe/dup2 order and the EINTR retry loop | Showvik |
| `src/jobs.c` | Helped with the `SIGCHLD` handler and the `fg`/`bg` resume path | Showvik |
| `src/history.c` | Helped add the epoch-tab log format and `history -t` | Nihal |
| `src/builtins.c` | Helped with the `%%n` help-text escaping and the dispatch table | Nihal |
| `src/sysmon.c` | Helped with the `/proc/stat` two-sample CPU calculation | Raisa |
| `tests/run_tests.sh` | Helped write the assertion helpers and the FIFO-based signal tests | Raisa |
| `README.md` | Edited prose and tables; every technical claim was checked by hand | Showvik |
| Valgrind / ASan runs | Suggested the container command and read the reports | Showvik |

## 2. File-by-file mapping

`AI-assisted: yes` means the assistant drafted or reviewed part of the file.
`no` means no AI involvement is recorded for that file. This matches the header
comment at the top of every source file.

| File | AI-assisted | Owner | What the assistant did |
| --- | --- | --- | --- |
| `include/shell.h` | yes | Showvik | Drafted header comments; limits and structs are ours |
| `include/parser.h` | no | Showvik | Interface written by hand |
| `include/executor.h` | no | Showvik | Interface written by hand |
| `include/jobs.h` | no | Showvik | Interface written by hand |
| `include/builtins.h` | no | Nihal | Interface written by hand |
| `include/history.h` | no | Nihal | Interface written by hand |
| `include/sysmon.h` | no | Raisa | Interface written by hand |
| `src/main.c` | no | Showvik | REPL loop, prompt and timing written by us |
| `src/parser.c` | yes | Showvik | Scanner structure and overflow checks |
| `src/executor.c` | yes | Showvik | Review of the fork/pipe/dup2 order and `EINTR` loop |
| `src/jobs.c` | yes | Showvik | `SIGCHLD` handler and `fg`/`bg` resume path |
| `src/builtins.c` | yes | Nihal | Help-text escaping and the dispatch table |
| `src/history.c` | yes | Nihal | Timestamped log format and `history -t` |
| `src/sysmon.c` | yes | Raisa | Two-sample `/proc/stat` CPU calculation |
| `tests/run_tests.sh` | yes | Raisa | Assertion helpers and FIFO signal tests |
| `Makefile` | yes | Showvik | Drafted from our four-rule spec |
| `README.md` | yes | Showvik | Prose and table editing; facts checked by hand |
| `LICENSE`, `.gitignore` | no | Showvik | Standard files |

## 3. What AI did **not** do

- It did not run `git push`, open a pull request, or touch the GitHub remote.
  The team owns the repository and pushed it.
- It did not invent results. The sanitizer and Valgrind numbers in the README
  come from runs we executed and read ourselves (see section 5).
- It did not add `system()` or `popen()` anywhere. The only way a user command
  runs is `fork()` + `execvp()`.
- It did not introduce `malloc`, `strdup`, or `goto`.
- It did not write `docs/OS_CONCEPTS.md` or `docs/CODE_EXPLANATIONS.md`; those
  are written by the team in their own words.

## 4. How we checked the AI's output

Every AI-written change went through the same gate:

1. `make clean && make` had to build with `-Wall -Wextra` and no warnings.
2. `make test` had to stay green (73 checks).
3. The change had to be explainable in the viva in our own words, or it was
   rewritten. Two examples:
   - The first `fg`/`bg` attempt printed `Stopped` but never added the job to the
     table, so `fg` said "no current job". We found it by running the Ctrl+Z
     path by hand and fixed it by calling `jobs_add_stopped` from
     `wait_foreground`.
   - The first `sysmon` CPU line divided by `total2 - total1` without checking
     for zero, which can happen if the samples land in the same tick. The guard
     was added before the commit.
4. Anything that could not be justified was deleted.

## 5. Verification runs (numbers in the README)

These are the actual runs behind the claims in `README.md`, done in a clean
Ubuntu 24.04 container with GCC 13 because the host toolchain was missing the
AddressSanitizer runtime:

| Check | Command | Result |
| --- | --- | --- |
| Native tests | `make test` (Fedora, GCC 16) | `passed: 73 failed: 0 skipped: 0` |
| Container tests | `./tests/run_tests.sh` (Ubuntu 24.04, GCC 13) | `passed: 70 failed: 0 skipped: 3` (SIGTSTP is discarded for orphaned process groups inside a container, so three signal tests skip) |
| ASan + UBSan | `make debug`, then a scripted session | no `AddressSanitizer` or `runtime error` reports |
| Valgrind | `valgrind --leak-check=full --show-leak-kinds=all --track-fds=yes ./mysh` | `ERROR SUMMARY: 0 errors`; `All heap blocks were freed -- no leaks are possible`; `FILE DESCRIPTORS: 3 open (3 std) at exit` |

## 6. Time split (rough)

- Design and module split: ours, before any AI text existed.
- First draft of each module: roughly 60% hand-written, 40% AI-drafted, then
  edited heavily.
- Tests: written by us against the spec, with AI helping on the shell harness.
- README and guides: AI-assisted editing, human-verified facts.

## 7. Declaration

We understand every line we submitted. If asked to explain or rewrite any
function in the viva, we can. The AI was a tool, not an author: the design
decisions and the responsibility for correctness are ours.

Signed:

- Showvik Sharma — 242-115-235
- Fardin Mahtab Nihal Khan — 242-115-206
- Maisha Farjana Raisa — 242-115-238
