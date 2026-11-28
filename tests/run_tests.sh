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
    sed -E 's/mysh:[^$]*\$ //g'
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
