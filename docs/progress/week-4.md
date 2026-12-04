# Week 4 progress report

**Dates:** Sat 28 – Sun 29 November 2026, plus the final documentation pass on
Fri 4 – Sat 5 December 2026
**Goal:** testing, documented features, and final submission

## Done

| Commit | Author | Work |
|---|---|---|
| `d682407` | Raisa | tests: a harness that runs the real binary |
| `d96e162` | Raisa | tests: startup, quotes, builtins, redirects |
| `710ef34` | Raisa | tests: pipes, syntax errors, background jobs |
| `2ccbba3` | Raisa | tests: signals, zombies, history |
| `2b96558` | Showvik | README: what it is and how to build/run |
| `2af0acb` | Showvik | README: signals, sysmon, tests and the demo |
| `f016763` | Nihal | history: stamp every line with the time it ran |
| `8310428` | Raisa | sysmon: CPU usage from `/proc/stat` |
| `f5216e6` | Showvik | executor: exit with status 1 when `exec` fails |
| `6398b66` | Showvik | jobs: keep a stopped pipeline in the job table |
| `1af2cd6` | Showvik | jobs: `fg` and `bg` |
| `022183e` | Nihal | builtins: wire up `fg` and `bg` |
| `78578ce` | Showvik | main: coloured prompt and timing tag |
| `7746a60` | Showvik | README: `fg`, `bg`, CPU usage and the new tests |
| `f6fb56b` | Raisa | tests: `fg`, `bg`, CPU, timestamps and the prompt |
| merge | Showvik | `merge dev into main` |

Total: **15 feature commits plus the merge**. Test count grew from 0 to 73,
with 17 added in the last testing pass.

The final documentation pass adds `docs/`, the demo capture, per-file header
comments, issue/PR templates and examples; it does not change shell behaviour.

## Results

- `make test`: **73 passed, 0 failed, 0 skipped** on a real terminal.
- Ubuntu 24.04 container: 70 passed, 3 skipped (SIGTSTP is discarded for an
  orphaned process group).
- AddressSanitizer/UBSan: no reports.
- Valgrind: `ERROR SUMMARY: 0 errors`, no leaks.

## What was hard

- The stopped-job path: `waitpid(WUNTRACED)` reports `WIFSTOPPED`, but the job
  must be put in the table or `fg` cannot find it. Fixed in `6398b66`.
- CPU% needs two `/proc/stat` samples; a zero delta had to be guarded.
- The signal tests needed a FIFO to keep the shell alive while a signal was
  sent, and they skip cleanly where the container will not deliver `SIGTSTP`.

## Next

Freeze features, review the documentation, run the fresh-clone check, and tag
the release.
