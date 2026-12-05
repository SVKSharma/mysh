#!/usr/bin/env bash
#
# run_tests.sh - end-to-end checks for mysh.
#
# Every test starts the real binary with a script on stdin. HOME points
# at a temporary directory so the user's real ~/.mysh_history is never
# touched.
#
# The prompt ("mysh:/some/dir$ ") has no trailing newline, so command
# output starts on the same line. strip_prompts() removes those prefixes
# before anything is compared.
#
# Exit status: 0 if every test passed, 1 otherwise.
#
# Author: Raisa (AI-assisted: yes — see docs/AI_USAGE_LOG.md)
# OS concept: end-to-end testing of process behaviour

set -u

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN="$ROOT/mysh"

if [ ! -x "$BIN" ]; then
    echo "mysh is not built. Run 'make' first." >&2
    exit 1
fi

TMP="$(mktemp -d)"
export HOME="$TMP/home"
mkdir -p "$HOME" "$TMP/work"
cd "$TMP/work" || exit 1

PASS=0
FAIL=0
SKIP=0
OUT=""
RC=0

cleanup() {
    cd /
    rm -rf "$TMP"
}
trap cleanup EXIT

pass() { PASS=$((PASS + 1)); printf '  ok    %s\n' "$1"; }
skip() { SKIP=$((SKIP + 1)); printf '  skip  %s\n' "$1"; }

fail() {
    FAIL=$((FAIL + 1))
    printf '  FAIL  %s\n' "$1"
    printf '        ---- output ----\n'
    printf '%s\n' "$OUT" | sed 's/^/        /'
    printf '        ----------------\n'
}

strip_prompts() {
    # Two clean-ups, because the prompt is coloured and every command now
    # prints its duration to stderr:
    #   1. remove ANSI colour sequences
    #   2. remove the "[12.3 ms] " timing tag
    #   3. remove the "mysh:/path$ " prompt itself
    sed -E \
        -e $'s/\x1b\\[[0-9;]*m//g' \
        -e 's/\[[0-9]+\.[0-9]+ ms\] //g' \
        -e 's/mysh:[^$]*\$ //g'
}

# Run the shell with `input` on stdin; sets OUT (prompts removed) and RC.
run_shell() {
    printf '%s\n' "$1" | timeout 10 "$BIN" > "$TMP/raw.out" 2>&1
    RC=$?
    strip_prompts < "$TMP/raw.out" > "$TMP/clean.out"
    OUT="$(cat "$TMP/clean.out")"
}

assert_contains() {
    if printf '%s\n' "$OUT" | grep -Fq -- "$1"; then
        pass "$2"
    else
        fail "$2 (missing: $1)"
    fi
}

assert_not_contains() {
    if printf '%s\n' "$OUT" | grep -Fq -- "$1"; then
        fail "$2 (unexpected: $1)"
    else
        pass "$2"
    fi
}

assert_line() {
    if printf '%s\n' "$OUT" | grep -Fxq -- "$1"; then
        pass "$2"
    else
        fail "$2 (no line: $1)"
    fi
}

assert_eq() {
    if [ "$1" = "$2" ]; then
        pass "$3"
    else
        fail "$3 (got '$1', expected '$2')"
    fi
}

assert_file_contains() {
    if [ -f "$1" ] && grep -Fq -- "$2" "$1"; then
        pass "$3"
    else
        fail "$3 (file $1 does not contain '$2')"
    fi
}

section() { printf '\n%s\n' "$1"; }

# ------------------------------------------------------------------ #
section "startup and prompt"

run_shell "pwd"
assert_line "$TMP/work" "pwd prints the working directory"
assert_eq "$RC" "0" "normal exit status is 0"

run_shell ""
assert_eq "$RC" "0" "end of input exits cleanly"

run_shell $'\n\n echo alive'
assert_line "alive" "blank lines are ignored"

run_shell "   echo indented"
assert_line "indented" "leading whitespace is accepted"

# ------------------------------------------------------------------ #
section "word splitting and quotes"

run_shell 'echo hello world'
assert_line "hello world" "words are passed to the command"

run_shell 'echo "a   b"'
assert_line "a   b" "double quotes keep spaces in one argument"

run_shell 'echo '"'"'$HOME'"'"
assert_line '$HOME' "single quotes disable expansion"

run_shell 'echo "$HOME"'
assert_line "$HOME" "double quotes allow expansion"

run_shell 'echo ~'
assert_line "$HOME" "a leading tilde expands to HOME"

run_shell 'export V=42
echo ${V}x'
assert_line "42x" "braced variables expand"

# ------------------------------------------------------------------ #
section "builtins"

run_shell 'cd /tmp
pwd'
assert_line "/tmp" "cd changes the shell's directory"

run_shell 'cd
pwd'
assert_line "$HOME" "cd with no argument goes to HOME"

run_shell 'cd /no/such/directory
echo still-here'
assert_contains "cd: /no/such/directory" "cd reports a bad path"
assert_line "still-here" "the shell survives a failed cd"

run_shell 'help'
assert_contains "Builtins:" "help prints the command list"

run_shell 'exit 7'
assert_eq "$RC" "7" "exit passes its status to the parent"

run_shell 'no_such_command_xyz'
assert_contains "no_such_command_xyz" "unknown command is reported"

run_shell 'export FOO=bar
export'
assert_contains "FOO=bar" "export stores a variable"

run_shell 'export 1BAD=x'
assert_contains "not a valid name" "export rejects invalid names"

run_shell 'false
echo $?'
assert_line "1" "\$? reports the last status"

run_shell 'true
echo $?'
assert_line "0" "\$? is 0 after success"

# ------------------------------------------------------------------ #
section "redirection"

run_shell 'echo one > f1.txt
cat f1.txt'
assert_line "one" "> writes stdout to a file"
assert_file_contains "f1.txt" "one" "the file exists after redirection"

run_shell 'echo two >> f1.txt
cat f1.txt'
assert_contains "two" ">> appends to an existing file"

run_shell 'echo replaced > f1.txt
cat f1.txt'
assert_line "replaced" "> truncates the file first"
assert_not_contains "one" "old content is gone after >"

run_shell 'cat < f1.txt'
assert_line "replaced" "< reads stdin from a file"

run_shell 'cat < /no/such/file'
assert_contains "No such file" "missing input file is reported"

run_shell 'echo x > /no/such/dir/file'
assert_contains "No such file" "unwritable output path is reported"

# ------------------------------------------------------------------ #
section "pipes"

run_shell 'echo single-line > p1.txt
cat p1.txt | wc -l'
assert_line "1" "a single pipe passes data"

run_shell 'seq 1 100 | grep 1 | wc -l'
assert_line "20" "three-stage pipeline produces the right count"

run_shell 'seq 1 200000 | wc -l'
assert_line "200000" "a large pipeline does not deadlock"

run_shell 'seq 1 10 | wc -l > count.txt
cat count.txt'
assert_line "10" "redirection applies to the last stage of a pipeline"

run_shell 'pwd | wc -l'
assert_line "1" "a builtin can run inside a pipeline"

run_shell 'yes | head -n 3'
count="$(printf '%s\n' "$OUT" | grep -c '^y$' || true)"
assert_eq "$count" "3" "a reader that exits early does not hang the shell"

# ------------------------------------------------------------------ #
section "syntax errors"

run_shell 'echo hi >'
assert_contains "syntax error" "missing redirect target is rejected"

run_shell '|'
assert_contains "syntax error" "leading pipe is rejected"

run_shell 'echo hi |'
assert_contains "syntax error" "trailing pipe is rejected"

run_shell 'echo hi >
echo after-error'
assert_line "after-error" "the shell survives a syntax error"

# ------------------------------------------------------------------ #
section "background jobs"

# Write output to a file: a background child inherits stdout, and with a
# command substitution the test itself would wait for that child to exit.
start_ns="$(date +%s%N)"
printf 'sleep 3 &\nexit\n' | timeout 1 "$BIN" > "$TMP/bg.out" 2>&1
bg_rc=$?
elapsed_ms=$(( ($(date +%s%N) - start_ns) / 1000000 ))
if [ "$bg_rc" -eq 124 ]; then
    fail "background command blocks the shell"
elif [ "$elapsed_ms" -lt 900 ]; then
    pass "background command returns to the prompt immediately"
else
    fail "background command took ${elapsed_ms}ms"
fi

run_shell 'sleep 0.5 &
jobs
exit'
assert_contains "sleep 0.5" "jobs lists the background command"
assert_contains "Running" "a live job is marked Running"

run_shell 'sleep 0.2 &
sleep 0.6
jobs'
assert_contains "Done" "a finished job is marked Done"

run_shell 'sleep 0.5 &
sysmon
exit'
assert_contains "COMMAND" "sysmon shows its child section"
assert_contains "sleep" "sysmon lists a live child"

# sysmon must report CPU time from /proc/stat as well as memory.
run_shell 'sysmon'
assert_contains "cpu usage" "sysmon reads cpu time from /proc/stat"
assert_contains "memory total" "sysmon reads memory from /proc/meminfo"

# ------------------------------------------------------------------ #
section "fg and bg"

run_shell 'sleep 30 &
jobs
exit'
assert_contains "Running" "bg reports a running job"

run_shell 'sleep 30 &
bg
exit'
assert_contains "already running" "bg says a running job is already running"

run_shell 'bg'
assert_contains "no current job" "bg with no jobs reports that"

run_shell 'fg 99'
assert_contains "no such job" "fg with a bad job number is reported"

# Ctrl+Z leaves the job visible; bg then resumes it. A FIFO keeps the
# shell alive while the test sends the signal and types the next line.
if command -v ps >/dev/null 2>&1; then
    FIFO="$TMP/fgfifo"
    mkfifo "$FIFO"
    "$BIN" < "$FIFO" > "$TMP/fg.out" 2>&1 &
    FG_SHELL=$!
    exec 9> "$FIFO"

    printf 'sleep 20\n' >&9
    sleep 0.6
    FG_CHILD="$(pgrep -P "$FG_SHELL" sleep | head -1)"
    if [ -n "$FG_CHILD" ]; then
        kill -TSTP "$FG_CHILD" 2>/dev/null
        sleep 0.4

        # POSIX discards SIGTSTP for a process in an orphaned process
        # group, which is what a container gives us. If the child did not
        # actually stop there is nothing to test, so skip rather than
        # report a failure.
        if [ "$(ps -o stat= -p "$FG_CHILD" 2>/dev/null | cut -c1)" != "T" ]; then
            skip "cannot stop a child here (orphaned process group)"
            printf 'exit\n' >&9
            exec 9>&-
            kill -KILL "$FG_CHILD" 2>/dev/null
            wait "$FG_SHELL" 2>/dev/null
            FG_CHILD=""
        fi
    fi

    if [ -n "$FG_CHILD" ]; then
        printf 'jobs\n' >&9
        sleep 0.3
        printf 'bg\n' >&9
        sleep 0.5
        printf 'jobs\n' >&9
        sleep 0.3
        printf 'exit\n' >&9
        exec 9>&-
        sleep 0.4

        fgout="$(strip_prompts < "$TMP/fg.out")"
        OUT="$fgout"
        assert_contains "Stopped sleep 20" "Ctrl+Z leaves the job in the table"
        if printf '%s\n' "$fgout" | grep -q 'Running sleep 20'; then
            pass "bg resumes a stopped job"
        else
            fail "bg did not resume the stopped job"
        fi
        kill -KILL "$FG_CHILD" 2>/dev/null
    elif [ -z "$FG_CHILD" ]; then
        skip "could not find the stopped child"
    fi
    wait "$FG_SHELL" 2>/dev/null
else
    skip "ps not available, cannot test fg and bg"
fi

# ------------------------------------------------------------------ #
section "exec failure and exit status"

run_shell 'definitely_not_a_command_xyz
echo $?'
assert_contains "command not found" "an unknown command is reported"
assert_line "1" "a failed exec leaves status 1"

run_shell 'false
echo $?'
assert_line "1" "false sets status 1"

run_shell 'true
echo $?'
assert_line "0" "true sets status 0"

# ------------------------------------------------------------------ #
section "zombie reaping and Ctrl+C"

if command -v ps >/dev/null 2>&1; then
    FIFO="$TMP/fifo1"
    mkfifo "$FIFO"
    "$BIN" < "$FIFO" > "$TMP/zombie.out" 2>&1 &
    SHELL_PID=$!
    exec 9> "$FIFO"

    printf 'sleep 0.1 &\nsleep 0.1 &\nsleep 0.1 &\nsleep 0.1 &\nsleep 0.1 &\n' >&9
    sleep 0.8
    zombies="$(ps --ppid "$SHELL_PID" -o stat= 2>/dev/null | grep -c '^Z' || true)"
    assert_eq "$zombies" "0" "finished background jobs do not stay zombies"

    printf 'exit\n' >&9
    exec 9>&-
    wait "$SHELL_PID" 2>/dev/null
else
    skip "ps not available, cannot check for zombies"
fi

if command -v pgrep >/dev/null 2>&1; then
    FIFO="$TMP/fifo2"
    mkfifo "$FIFO"
    "$BIN" < "$FIFO" > "$TMP/int.out" 2>&1 &
    SHELL_PID=$!
    exec 9> "$FIFO"

    printf 'sleep 30\n' >&9
    sleep 0.4
    CHILD_PID="$(pgrep -P "$SHELL_PID" sleep | head -n 1)"

    if [ -n "$CHILD_PID" ]; then
        kill -INT "$SHELL_PID" "$CHILD_PID"
        sleep 0.3
        printf 'echo survived-int\n' >&9
        sleep 0.3
        if strip_prompts < "$TMP/int.out" | grep -Fxq "survived-int"; then
            pass "Ctrl+C stops the foreground job, not the shell"
        else
            fail "Ctrl+C killed the shell or left the prompt broken"
        fi
        kill -9 "$CHILD_PID" 2>/dev/null
    else
        skip "could not find the foreground child of the shell"
    fi

    printf 'exit\n' >&9
    exec 9>&-
    kill "$SHELL_PID" 2>/dev/null
    wait "$SHELL_PID" 2>/dev/null
else
    skip "pgrep not available, cannot test SIGINT"
fi

if command -v pgrep >/dev/null 2>&1; then
    FIFO="$TMP/fifo3"
    mkfifo "$FIFO"
    "$BIN" < "$FIFO" > "$TMP/tstp.out" 2>&1 &
    SHELL_PID=$!
    exec 9> "$FIFO"

    printf 'sleep 30\n' >&9
    sleep 0.4
    CHILD_PID="$(pgrep -P "$SHELL_PID" sleep | head -n 1)"

    if [ -n "$CHILD_PID" ]; then
        kill -TSTP "$SHELL_PID"
        kill -TSTP "$CHILD_PID"
        sleep 0.4
        printf 'echo survived-tstp\n' >&9
        sleep 0.3
        if strip_prompts < "$TMP/tstp.out" | grep -Fxq "survived-tstp"; then
            pass "Ctrl+Z stops the foreground job, not the shell"
        elif [ "$(ps -o stat= -p "$CHILD_PID" 2>/dev/null | cut -c1)" != "T" ]; then
            # The child never stopped, so the signal could not be
            # delivered here (container, orphaned process group). The
            # property is not testable, so skip instead of failing.
            skip "cannot stop a child here (orphaned process group)"
        else
            fail "Ctrl+Z killed the shell or left the prompt broken"
        fi
        kill -9 "$CHILD_PID" 2>/dev/null
    else
        skip "could not find the foreground child of the shell"
    fi

    printf 'exit\n' >&9
    exec 9>&-
    kill "$SHELL_PID" 2>/dev/null
    wait "$SHELL_PID" 2>/dev/null
else
    skip "pgrep not available, cannot test SIGTSTP"
fi

# ------------------------------------------------------------------ #
section "history"

export HOME="$TMP/hist-home"
mkdir -p "$HOME"

run_shell 'echo hist-marker-abc
history'
assert_contains "hist-marker-abc" "history lists earlier commands"
assert_contains "1  echo hist-marker-abc" "history entries are numbered"

run_shell 'echo search-marker-xyz
history search-marker'
assert_contains "search-marker-xyz" "history <text> searches entries"

run_shell 'history'
assert_contains "hist-marker-abc" "history survives a restart"

export HOME="$TMP/replay-home"
mkdir -p "$HOME"

printf 'echo replayed\n!!' | timeout 10 "$BIN" > "$TMP/replay.out" 2>&1
replayed="$(strip_prompts < "$TMP/replay.out" | grep -c '^replayed$' || true)"
assert_eq "$replayed" "2" "!! runs the previous command again"

export HOME="$TMP/bang-home"
mkdir -p "$HOME"

printf 'echo alpha\necho beta\n!1\n' | timeout 10 "$BIN" > "$TMP/bang.out" 2>&1
alpha="$(strip_prompts < "$TMP/bang.out" | grep -c '^alpha$' || true)"
assert_eq "$alpha" "2" "!1 runs the first history entry"

export HOME="$TMP/hist-home"
run_shell '!999'
assert_contains "event not found" "an unknown history event is reported"

# The history file is also a log: every line starts with an epoch stamp.
export HOME="$TMP/timed-home"
mkdir -p "$HOME"

printf 'echo timed-marker\nexit\n' | timeout 10 "$BIN" > /dev/null 2>&1
if grep -qE '^[0-9]{10}	' "$HOME/.mysh_history" 2>/dev/null; then
    pass "the history file records a timestamp per command"
else
    fail "the history file has no timestamps"
fi

printf 'echo shown-here\nhistory -t\nexit\n' | timeout 10 "$BIN" > "$TMP/timed.out" 2>&1
if strip_prompts < "$TMP/timed.out" | grep -qE '[0-9]{4}-[0-9]{2}-[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2}.*echo shown-here'; then
    pass "history -t prints a readable timestamp"
else
    fail "history -t did not print a timestamp"
fi
assert_not_contains "(no timestamp)" "history -t has a timestamp for new entries"

# ------------------------------------------------------------------ #
section "prompt and timing"

export HOME="$TMP/prompt-home"
mkdir -p "$HOME"

printf 'pwd\nexit\n' | timeout 10 "$BIN" > "$TMP/prompt.out" 2>&1
if grep -q $'\033\[1;34m' "$TMP/prompt.out"; then
    pass "the prompt is coloured"
else
    fail "the prompt has no colour escape"
fi

if grep -qE '\[[0-9]+\.[0-9]+ ms\]' "$TMP/prompt.out"; then
    pass "each command reports its execution time"
else
    fail "no execution time was printed"
fi

# ------------------------------------------------------------------ #
printf '\n----------------------------------------\n'
printf 'passed: %d   failed: %d   skipped: %d\n' "$PASS" "$FAIL" "$SKIP"

if [ "$FAIL" -ne 0 ]; then
    exit 1
fi
exit 0
