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
