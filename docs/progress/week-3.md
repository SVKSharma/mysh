# Week 3 progress report

**Dates:** Thu 26 – Fri 27 November 2026
**Goal:** advanced features — `sysmon`, `export`, and the first complete build

## Done

| Commit | Author | Work |
|---|---|---|
| `306a0c1` | Nihal | builtins: `export` with a name check |
| `8c14bd1` | Nihal | builtins: the dispatch table |
| `021ac37` | Raisa | sysmon: uptime, load and memory from `/proc` |
| `fd27181` | Raisa | sysmon: parse `/proc/<pid>/stat`, find the last bracket |
| `688c5b0` | Raisa | sysmon: print the child rows |
| `4a3fec4` | Raisa | sysmon: put the whole report together |
| `b54bf8b` | Showvik | main: the prompt with the current directory |
| `5b52114` | Showvik | main: the REPL loop — it links now |

Total: **8 commits**. The first full link is `5b52114`, because `builtins.c`
calls `run_sysmon()` and the REPL needs every module present.

## What worked

- Reading `/proc` is just file I/O; parsing the fields is the only tricky part.
- The command name in `/proc/<pid>/stat` can contain spaces and parentheses, so
  the parser finds the **last** `)` and reads fields after it.

## What was hard

- `/proc/<pid>/stat` field numbering: state is field 3, ppid 4, utime/stime
  14/15, RSS 24.
- A process can exit between `readdir` and `fopen`; the code skips that entry
  instead of failing the whole report.

## Next week

End-to-end tests, README, `fg`/`bg`, CPU usage, timestamped history, and the
final polish.
