# Week 1 progress report

**Dates:** Sat 21 – Sun 22 November 2026
**Goal:** foundations — headers, Makefile, tokenizer, parser, executor start

## Done

| Commit | Author | Work |
|---|---|---|
| `98b39eb` | Showvik | `shell.h`: limits, `Command`, `Pipeline`, `last_status` |
| `9cb8421` | Showvik | the rest of the headers and the Makefile |
| `67910a2` | Showvik | parser: character helpers and the word buffer |
| `0832c8a` | Showvik | parser: `$VAR`, `${VAR}` and `$?` expansion |
| `2bb1050` | Showvik | parser: quotes and operator tokens |
| `a3238ef` | Showvik | parser: read one word at a time |
| `01ae109` | Showvik | parser: tokenize the whole line |
| `0618aed` | Showvik | parser: redirects and filling the command struct |
| `8a65190` | Showvik | parser: `parse_line` glues the stages together |
| `263e00f` | Showvik | executor: open the file and `dup2` it |
| `7b7b54c` | Showvik | executor: close the pipes and reset signals in the child |

Total: **11 commits**. The project builds after `9cb8421`; the parser and
executor pieces compile individually before `main.c` exists.

## What worked

- Splitting the parser into small steps (helpers → word → token → pipeline) made
  each commit reviewable.
- Deciding the fixed-size data model first meant no later rewrite.

## What was hard

- Quoting and expansion in one scan: `'...'` must not expand, `"..."` must
  expand but not split, and a bare `~` expands only at the start of a word.
- Forgetting to close an unused pipe end would hang a reader; the child now
  closes every pipe descriptor.

## Next week

Executor completion, job table, history array and builtins.
