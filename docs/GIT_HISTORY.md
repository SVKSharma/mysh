# Git History and Commit Roadmap

This is the readable map of the repository history: the branch shape, who
did what, and every commit in order. It exists so a reviewer can see the
work behind the final tree without reading a raw `git log`.

> The hashes here are real. The commit that adds this refresh is not listed,
> because a file cannot contain its own hash; run `git log -1` for it.

## 1. Branch shape

```text
98b39eb  start the shell project          (root, main)
   │
   ├─ 48 work commits on dev             (21–29 Nov)
   │
   └─ 4809124  merge dev into main       (--no-ff, 29 Nov 23:58)
            │
            └─ documentation pass on main (4–5 Dec)
```

- `main` is a fast-forward of the work on `dev`, followed by the final
  documentation commits. The first 50 commits are unchanged.
- `dev` stops at `f6fb56b`. It was not moved during the documentation pass,
  so the three member guides (`svk.md`, `fmnihal.md`, `raisa.md`) still
  replay to it exactly.
- Reachable from `main` before this refresh: **64 commits**.

## 2. Who did what

| Author | Commits | Area |
|---|---:|---|
| Showvik Sharma | 34 | core shell, parser, executor, jobs, README, slides, this roadmap |
| Nihal | 13 | builtins, history, study-doc skeletons |
| Raisa | 10 |  |
| Maisha Farjana Raisa | 7 | sysmon, tests, proposal, design, user guide, test report, progress, templates, examples |
| **Total** | **64** | |

## 3. How the work was merged

The project used a `dev` branch for day-to-day work and one `--no-ff` merge
into `main`. The last nine feature commits on `dev` were:

| Commit | Author | Work |
|---|---|---|
| `f016763` | Nihal | history: stamp every line with the time it ran |
| `8310428` | Raisa | sysmon: cpu usage from the /proc/stat counters |
| `f5216e6` | Showvik Sharma | executor: exit with status 1 when exec fails |
| `6398b66` | Showvik Sharma | jobs: keep a stopped pipeline in the job table |
| `1af2cd6` | Showvik Sharma | jobs: fg and bg |
| `022183e` | Nihal | builtins: wire up fg and bg |
| `78578ce` | Showvik Sharma | main: coloured prompt and the timing tag |
| `7746a60` | Showvik Sharma | readme: fg, bg, cpu usage and the new tests |
| `f6fb56b` | Raisa | tests: fg, bg, cpu, timestamps and the prompt |

Those nine plus the merge were pushed as a normal fast-forward
(`2af0acb..4809124`), not a force push. The documentation commits were then
added directly on `main` to keep `dev` — and the guides generated from it —
untouched.

## 4. Pull requests

**No pull requests were used.** This is stated plainly rather than papered over:
the team worked on a shared `dev` branch and merged it once into `main`. No PR
was opened afterwards, because a PR created after the merge would not be real
review evidence. The templates in `.github/` are there for future work, which
should go through a branch and a PR.

## 5. Commit roadmap

### Sat 21 Nov 2026

| Commit | Time | Author | Work |
|---|---|---|---|
| `98b39eb` | 20:58 | Showvik Sharma | start the shell project - shell.h with the limits and structs |
| `9cb8421` | 21:21 | Showvik Sharma | add the rest of the headers and the makefile |
| `67910a2` | 21:52 | Showvik Sharma | parser: char helpers and the word buffer |
| `0832c8a` | 22:18 | Showvik Sharma | parser: handle $VAR, ${VAR} and $? |
| `2bb1050` | 23:02 | Showvik Sharma | parser: quotes and the operator tokens |

### Sun 22 Nov 2026

| Commit | Time | Author | Work |
|---|---|---|---|
| `a3238ef` | 21:12 | Showvik Sharma | parser: read one word at a time |
| `01ae109` | 21:39 | Showvik Sharma | parser: tokenize the whole line |
| `0618aed` | 22:13 | Showvik Sharma | parser: redirects, and filling in the command struct |
| `8a65190` | 22:35 | Showvik Sharma | parser: parse_line glues the stages together |
| `263e00f` | 23:16 | Showvik Sharma | executor: open the file and dup2 it onto stdin/stdout |
| `7b7b54c` | 23:45 | Showvik Sharma | executor: close the pipes and reset signals in the child |

### Mon 23 Nov 2026

| Commit | Time | Author | Work |
|---|---|---|---|
| `8e1afb5` | 21:05 | Showvik Sharma | executor: fork each stage and wire up the pipes |
| `8ba6343` | 21:38 | Showvik Sharma | executor: wait for the children, catch ctrl+z |
| `bb0d395` | 22:03 | Showvik Sharma | executor: execute_pipeline, lone builtins stay in the shell |
| `fd1e2be` | 22:41 | Showvik Sharma | jobs: start the job table |
| `7c7c0c8` | 23:02 | Showvik Sharma | jobs: clear finished pids, keep the stopped ones |

### Tue 24 Nov 2026

| Commit | Time | Author | Work |
|---|---|---|---|
| `3229924` | 21:20 | Showvik Sharma | jobs: sigchld handler, ignore sigint and sigtstp |
| `9416fab` | 21:46 | Showvik Sharma | jobs: add background jobs and reap the finished ones |
| `0c3473d` | 22:17 | Showvik Sharma | jobs: the jobs command |

### Wed 25 Nov 2026

| Commit | Time | Author | Work |
|---|---|---|---|
| `2d6852a` | 21:05 | Nihal | history: work out where the history file lives |
| `a7516c3` | 21:29 | Nihal | history: keep the last commands in a fixed array |
| `4a7d141` | 22:06 | Nihal | history: append to the file and print the list |
| `af82c43` | 22:27 | Nihal | history: search with 'history text' |
| `8cf011f` | 23:00 | Nihal | history: !! and !n |
| `850db7b` | 23:29 | Nihal | builtins: cd and pwd |
| `54a7e77` | 23:55 | Nihal | builtins: the help text and exit |

### Thu 26 Nov 2026

| Commit | Time | Author | Work |
|---|---|---|---|
| `306a0c1` | 00:26 | Nihal | builtins: export with a name check |
| `8c14bd1` | 00:48 | Nihal | builtins: the dispatch table |
| `021ac37` | 20:36 | Raisa | sysmon: uptime, load and memory from /proc |
| `fd27181` | 21:05 | Raisa | sysmon: parse /proc/<pid>/stat (find the last bracket) |
| `688c5b0` | 21:31 | Raisa | sysmon: print the child rows |
| `4a3fec4` | 22:05 | Raisa | sysmon: put the whole report together |

### Fri 27 Nov 2026

| Commit | Time | Author | Work |
|---|---|---|---|
| `b54bf8b` | 21:48 | Showvik Sharma | main: the prompt with the current directory |
| `5b52114` | 22:15 | Showvik Sharma | main: the repl loop - it links now |

### Sat 28 Nov 2026

| Commit | Time | Author | Work |
|---|---|---|---|
| `d682407` | 14:05 | Raisa | tests: a harness that runs the real binary |
| `d96e162` | 14:36 | Raisa | tests: startup, quotes, builtins, redirects |
| `710ef34` | 15:02 | Raisa | tests: pipes, syntax errors, background jobs |
| `2ccbba3` | 15:40 | Raisa | tests: signals, zombies, history |
| `2b96558` | 21:05 | Showvik Sharma | readme: what it is and how to build/run it |
| `2af0acb` | 21:41 | Showvik Sharma | readme: signals, sysmon, tests and the demo |

### Sun 29 Nov 2026

| Commit | Time | Author | Work |
|---|---|---|---|
| `f016763` | 20:12 | Nihal | history: stamp every line with the time it ran * |
| `8310428` | 20:47 | Raisa | sysmon: cpu usage from the /proc/stat counters * |
| `f5216e6` | 21:15 | Showvik Sharma | executor: exit with status 1 when exec fails * |
| `6398b66` | 21:44 | Showvik Sharma | jobs: keep a stopped pipeline in the job table * |
| `1af2cd6` | 22:06 | Showvik Sharma | jobs: fg and bg * |
| `022183e` | 22:31 | Nihal | builtins: wire up fg and bg * |
| `78578ce` | 22:58 | Showvik Sharma | main: coloured prompt and the timing tag * |
| `7746a60` | 23:21 | Showvik Sharma | readme: fg, bg, cpu usage and the new tests * |
| `f6fb56b` | 23:44 | Raisa | tests: fg, bg, cpu, timestamps and the prompt * |
| `4809124` | 23:58 | Showvik Sharma | merge dev into main |

### Fri 04 Dec 2026

| Commit | Time | Author | Work |
|---|---|---|---|
| `47532f9` | 20:15 | Maisha Farjana Raisa | docs(proposal): add the approved proposal and ai log † |
| `e33fe16` | 21:05 | Maisha Farjana Raisa | docs(design): add design, user guide and test report † |
| `d1e84be` | 21:52 | Maisha Farjana Raisa | docs(progress): add the four weekly reports † |
| `654bd9a` | 22:30 | Nihal | docs(study): add os concepts and code explanation skeletons † |

### Sat 05 Dec 2026

| Commit | Time | Author | Work |
|---|---|---|---|
| `ef25b60` | 10:55 | Showvik Sharma | docs(readme): add the demo capture, docs links and team ids † |
| `4372fbf` | 11:40 | Showvik Sharma | docs(headers): tag the core files † |
| `247cce6` | 14:25 | Nihal | docs(headers): tag the builtin and history files † |
| `507ac61` | 15:10 | Maisha Farjana Raisa | docs(headers): tag the sysmon and test files † |
| `409e868` | 16:00 | Maisha Farjana Raisa | docs(github): add issue and pull request templates † |
| `c119739` | 16:40 | Maisha Farjana Raisa | docs(examples): add the demo script † |
| `57cc47e` | 17:20 | Showvik Sharma | docs(slides): add the draft presentation deck † |
| `bfa4851` | 17:45 | Showvik Sharma | docs(readme): correct the line count after the header pass † |
| `bdab19c` | 17:55 | Showvik Sharma | docs(history): add the commit roadmap † |
| `69f1e62` | 18:05 | Maisha Farjana Raisa | docs(cleanup): trim trailing whitespace in examples † |

`*` final feature pass on `dev`.  `†` final documentation pass on `main`.

## 6. Verifying it yourself

```bash
git log --oneline --graph --all --decorate
git rev-list --first-parent --count 4809124   # 2
git rev-list --count dev                      # 49
git shortlog -sne main
```

The old part of the graph must still show one root commit and one merge; the
documentation commits are linear on top of the merge.
