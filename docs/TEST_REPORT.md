# Test Report

## 1. Environment

| Item | Value |
|---|---|
| OS | Fedora (host), Ubuntu 24.04 (container) |
| Compiler | GCC 16 (host), GCC 13 (container) |
| Build | GNU Make, `-std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g` |
| Test runner | `tests/run_tests.sh` (Bash) |
| Memory tools | AddressSanitizer + UBSan (`make debug`), Valgrind |

## 2. How to run

```bash
make            # build ./mysh
make test       # run every end-to-end check
```

Each check starts the real binary, writes a script to its stdin with a
10-second `timeout`, and compares the captured stdout+stderr after removing
ANSI colours, the `[12.3 ms]` tag and the `mysh:/path$ ` prompt. `HOME` points
at a temporary directory, so a test never touches the real `~/.mysh_history`.

## 3. Results

### Native terminal

```text
passed: 73   failed: 0   skipped: 0
```

### Ubuntu 24.04 container

```text
passed: 70   failed: 0   skipped: 3
```

The three skips are the `Ctrl+Z` checks. POSIX discards `SIGTSTP` for an
orphaned process group, and a container without a controlling terminal puts the
test shell in exactly that situation. The same checks pass on a normal
terminal, so the suite reports them as `skip`, never as `fail`.

## 4. Coverage by area

| Area | Checks | What is verified |
|---|---:|---|
| Startup and prompt | 5 | banner, prompt contains the working directory, normal exit, EOF exit, blank/indented input |
| Word splitting and quotes | 6 | spaces, single quotes, double quotes, escapes, `$VAR`, `$?` |
| Builtins | 11 | `cd`, `pwd`, `help`, `exit`, `export`, `history`, `jobs` basics |
| Redirection | 8 | `<`, `>`, `>>`, file priority over a pipe, overwrite vs append |
| Pipes | 6 | single and multi-stage pipes, large output, ordering |
| Syntax errors | 4 | empty stage, missing filename, too many stages, unknown `!n` |
| Background jobs and `sysmon` | 8 | `&`, `jobs` states, `sysmon` fields, job count |
| `fg` and `bg` | 6 | stop, list, resume, status after resume, second stop |
| Exec failure and exit status | 4 | `command not found`, `$?` = 1, signal status, syntax status 2 |
| Zombie reaping and Ctrl+C | 3 | finished background job reaped, Ctrl+C kills child not shell, Ctrl+Z stops child |
| History | 10 | numbering, search, persistence, `!!`, `!n`, unknown event, timestamps |
| Prompt and timing | 2 | ANSI colour present, execution-time tag present |
| **Total** | **73** | |

## 5. Bug log

| ID | Bug | Symptom | Root cause | Fix | Commit |
|---|---|---|---|---|---|
| B1 | Stopped foreground job was dropped | After `Ctrl+Z`, `jobs` showed nothing and `fg` said there was no job | `wait_foreground` noticed `WIFSTOPPED` but never added the pipeline to the table | Call `jobs_add_stopped` with the live pids | `6398b66` |
| B2 | `fg` / `bg` were not wired to the builtin dispatch | `fg` and `bg` were treated as external commands | Dispatch chain had no entries for them | Add `jobs_fg` / `jobs_bg` and the help text | `1af2cd6`, `022183e` |
| B3 | CPU usage divided by zero | `sysmon` printed `nan` or crashed when both samples landed in the same tick | `total2 - total1` was used as a divisor without a guard | Check for zero and print `0.0 %` | `8310428` |
| B4 | Failed `exec` did not report status 1 | `$?` was wrong after a bad command | Child fell through the failure path without a defined status | Print the error and `_exit(1)` | `f5216e6` |
| B5 | Pipeline could deadlock | `yes | head -1` style lines hung as data filled the pipe buffer | Waiting stage by stage | Fork every stage first, then wait; close both ends in parent and child | `8e1afb5`, `7b7b54c` |

The two bugs B1 and B3 were found by running the Ctrl+Z path and `sysmon` by
hand, not by the test suite; a test was added afterwards so they cannot return
silently.

## 6. Memory and descriptor checks

| Check | Command | Result |
|---|---|---|
| AddressSanitizer + UBSan | `make debug`, then a scripted session | no reports |
| Valgrind | `valgrind --leak-check=full --show-leak-kinds=all --track-fds=yes ./mysh` | `ERROR SUMMARY: 0 errors` |
| Leaks | same run | `All heap blocks were freed -- no leaks are possible` |
| Open descriptors | same run, `--track-fds=yes` | `3 open (3 std) at exit` |

The project performs no explicit heap allocation, so the leak result is expected;
the important part is that no invalid read or write appears.

## 7. Known gaps

- The suite is end-to-end only. There are no C unit tests for the parser or the
  `/proc` field parser; those functions are exercised indirectly through the
  shell.
- Signal tests need a real terminal (see the container note above).
- `sysmon` output depends on the machine, so the tests check for field labels
  and plausible values rather than exact numbers.
- The readline-style features (tab completion, `Ctrl+R`) are out of scope and
  untested.
