# User Guide

`mysh` is a small Unix-like shell for Linux. This guide explains how to build
it, how to use every command and operator, and what the error messages mean.

## 1. Requirements

- Linux (Ubuntu, Fedora, WSL2, or any system with `/proc`).
- GCC or Clang with C11 support.
- GNU Make.
- A terminal that understands ANSI colour (any modern terminal).

There are no third-party libraries to install.

## 2. Build and run

```bash
git clone https://github.com/SVKSharma/mysh.git
cd mysh
make
./mysh
```

`make` compiles every file in `src/` with `-Wall -Wextra -g` and links
`./mysh`. A successful start looks like this:

```text
mysh - type 'help' for commands, 'exit' to quit
mysh:/home/user$ 
```

The prompt is bold blue. The `[0.4 ms]` tag that appears before the prompt on
the next line is the time the previous command took. It is written to stderr so
it never lands inside a redirected file.

Leave with `exit`, `Ctrl+D`, or end of input.

### Make targets

| Command | What it does |
|---|---|
| `make` | Build `./mysh`. |
| `make run` | Build and start the shell. |
| `make test` | Run the 73-check end-to-end suite. |
| `make debug` | Build `./mysh-debug` with AddressSanitizer and UBSan. |
| `make valgrind` | Run the shell under Valgrind. |
| `make clean` | Remove objects and binaries. |
| `make install` | Install to `/usr/local/bin` (optional). |

## 3. Built-in commands

A builtin runs inside the shell process, so it can change the shell's own state.
When a builtin is used inside a pipeline it runs in the forked child instead.

### `cd [directory]`

Change the current directory. With no argument it goes to `$HOME`.

```text
mysh:/home/user$ cd /tmp
[0.1 ms] mysh:/tmp$ cd ~
[0.1 ms] mysh:/home/user$
```

### `pwd`

Print the current directory.

```text
mysh:/tmp$ pwd
/tmp
```

### `help`

Print the built-in manual.

```text
mysh:/tmp$ help
mysh - a small Unix-like shell
...
```

### `exit [status]`

Leave the shell. The optional status is converted with `atoi`; no argument means
0.

```text
mysh:/tmp$ exit 3
```

### `export [NAME=VALUE | NAME]`

- `export` with no argument prints the whole environment.
- `export NAME` prints the current value, or says it is not set.
- `export NAME=VALUE` sets it. The name must start with a letter or underscore
  and contain only letters, digits and underscores.

```text
mysh:/tmp$ export GREETING=hello
mysh:/tmp$ echo "$GREETING world"
hello world
mysh:/tmp$ export GREETING
GREETING=hello
mysh:/tmp$ export 1BAD=x
mysh: export: '1BAD' is not a valid name
```

The variable is inherited by every program started afterwards.

### `history`

| Form | Meaning |
|---|---|
| `history` | Print the numbered in-memory list (last 100 commands). |
| `history <text>` | Print only entries containing `<text>` (case-sensitive). |
| `history -t` | Print the on-disk log with readable timestamps. |

```text
mysh:/tmp$ history
   1  pwd
   2  ls -l
mysh:/tmp$ history ls
   2  ls -l
mysh:/tmp$ history -t
   1  2026-11-29 20:12:01  pwd
   2  2026-11-29 20:12:09  ls -l
```

The file `~/.mysh_history` stores one line per command as
`<epoch seconds>\t<command>`. It is appended immediately, so a crash does not
lose the commands already typed.

### `jobs`

Show tracked background and stopped jobs. Finished jobs are printed once and
then removed.

```text
mysh:/tmp$ jobs
[1] 12345 Running   sleep 30 &
[2] 12350 Stopped   sleep 100
```

### `fg [%n]` / `bg [%n]`

- `fg` resumes a stopped job and waits for it; the exit status goes into `$?`.
- `bg` resumes a stopped job and leaves it running in the background.
- With no argument, both pick the newest live job. `fg 2` and `fg %2` are the
  same.

```text
mysh:/tmp$ bg
[1] 12350 Running   sleep 100
mysh:/tmp$ fg
```

### `sysmon`

Print a live report read from `/proc`:

- the shell's pid and parent pid,
- uptime and load average,
- CPU usage from two `/proc/stat` samples 200 ms apart,
- total, free and available memory,
- the number of background jobs,
- a table of the shell's child processes.

```text
mysh:/tmp$ sysmon
mysh pid        : 62717
parent pid      : 62227
uptime          : 49h 7m 52s
load average    : 1.21 1.14 1.06
cpu usage       : 12.4 % (37 of 295 ticks busy)
memory total    : 15750 MB
memory free     : 1474 MB
memory available: 7989 MB
background jobs : 1

PID     STATE  CPU(s)   RSS(MB)  COMMAND
62720   S      0.00     2.1      sleep
```

| Column | Meaning |
|---|---|
| `PID` | Child process id. |
| `STATE` | `/proc/<pid>/stat` field 3 (`R`, `S`, `D`, `T`, `Z`, ...). |
| `CPU(s)` | `(utime + stime) / sysconf(_SC_CLK_TCK)`. |
| `RSS(MB)` | Resident memory from field 24, in pages, converted to MB. |
| `COMMAND` | The command name inside parentheses. |

## 4. Operators

| Operator | Example | Meaning |
|---|---|---|
| `|` | `ls | wc -l` | Connect stdout of one stage to stdin of the next. Up to 8 stages. |
| `>` | `ls > list.txt` | Redirect stdout; create or truncate the file. |
| `>>` | `echo hi >> list.txt` | Redirect stdout; append. |
| `<` | `wc -l < list.txt` | Redirect stdin from a file. |
| `&` | `sleep 30 &` | Run in the background and return to the prompt. |

File redirection takes priority over a pipe for the stage it appears on, so
`cmd > f | next` writes to `f`.

Examples:

```text
mysh:/tmp$ ls | wc -l
14
mysh:/tmp$ seq 1 100 | grep 7 | wc -l
19
mysh:/tmp$ ls > listing.txt
mysh:/tmp$ echo "second line" >> listing.txt
mysh:/tmp$ wc -l < listing.txt
2
```

## 5. Quoting and expansion

| Form | Behaviour |
|---|---|
| `'text'` | Everything literal; no expansion. |
| `"text"` | `$VAR` and `$?` expand; spaces do not split the word; `\"`, `\\`, `\$` collapse to one character. |
| `text` | `$VAR` and `$?` expand; `\x` escapes the next character. |
| `$NAME` | Value of an environment variable; an unknown name stays literal. |
| `${NAME}` | Same, with braces for a clear name boundary. |
| `$?` | Exit status of the last foreground command. |
| `~` | At the start of a word, expands to `$HOME`. |
| `\` | Escapes the next character outside quotes. |

```text
mysh:/tmp$ echo hello world
hello world
mysh:/tmp$ echo "spaces   stay"
spaces   stay
mysh:/tmp$ echo '$HOME is literal'
$HOME is literal
mysh:/tmp$ echo "$HOME expands"
/home/user expands
mysh:/tmp$ false
mysh:/tmp$ echo $?
1
```

## 6. History shortcuts

| Form | Meaning |
|---|---|
| `!!` | Run the previous command. |
| `!n` | Run entry number `n` from `history`. |

`!!` and `!n` are expanded before parsing, and the shell prints the expanded
line so you can see what ran. An out-of-range number prints `event not found`
and the line is skipped.

```text
mysh:/tmp$ echo hello
hello
mysh:/tmp$ !!
echo hello
hello
```

## 7. Signals

| Signal | Key | Shell | Child |
|---|---|---|---|
| `SIGINT` | `Ctrl+C` | ignored | reset to default, so it is interrupted |
| `SIGTSTP` | `Ctrl+Z` | ignored | reset to default, so it stops |
| `SIGCHLD` | child exit | handler reaps tracked jobs | reset to default before `exec` |

After `Ctrl+Z`, the stopped pipeline appears in `jobs` and can be resumed with
`fg` or `bg`.

## 8. Exit status and errors

`$?` is the status of the last foreground command:

- normal exit: the program's exit code,
- killed by a signal: `128 + signal` (for example `130` for `Ctrl+C`),
- syntax error: `2`,
- a command that cannot be executed: `1`.

Common messages:

| Message | Meaning |
|---|---|
| `mysh: foo: No such file or directory` | `execvp` could not find the program. |
| `mysh: foo: command not found` | The name is not on `PATH` (shown for `ENOENT`). |
| `mysh: cd: /x: No such file or directory` | `chdir` failed. |
| `mysh: export: NAME: not set` | `export NAME` found no value. |
| `mysh: syntax error: ...` | The parser rejected the line. |
| `event not found` | `!n` referred to an entry that does not exist. |

## 9. Limits

| Limit | Value |
|---|---|
| Arguments per command | 32 |
| Commands per pipeline | 8 |
| Tracked jobs | 32 |
| Input line length | 1024 characters |
| One word after expansion | 256 characters |
| In-memory history | 100 commands |

## 10. Troubleshooting

| Problem | Cause / fix |
|---|---|
| `make` fails to link `mysh` | An object file is stale: run `make clean && make`. |
| `sysmon` says `/proc` is missing | You are not on Linux; the rest of the shell still works. |
| `Ctrl+Z` does nothing in a container | POSIX discards `SIGTSTP` for orphaned process groups; use a real terminal. |
| `fg` says there is no job | The job table was empty, or the job already finished. |
| A pipeline hangs | A pipe end was left open; this build closes them, so report it as a bug. |

## 11. Three-minute demo script

```text
pwd
ls -l | grep .c | wc -l
echo first > demo.txt
echo second >> demo.txt
cat demo.txt
sleep 30 &
jobs
sysmon
history
history -t
!!
exit
```

For the job-control part, use a real terminal:

```text
sleep 100        # press Ctrl+Z
jobs
bg
jobs
fg
# press Ctrl+C
echo $?
```

In another terminal, run `ps -o pid,ppid,stat,cmd --ppid <mysh-pid>` to show the
child processes and confirm there are no zombies.
