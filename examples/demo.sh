#!/usr/bin/env bash
#
# demo.sh - a non-interactive smoke demo for mysh.
#
# It builds the shell if needed, points HOME at a temporary directory (so the
# real ~/.mysh_history is untouched) and feeds it the same commands used in the
# short demo. The interactive Ctrl+Z / fg / bg part needs a real terminal; see
# examples/README.md.
#
# Author: Raisa (AI-assisted: yes — see docs/AI_USAGE_LOG.md)
# OS concept: process creation, pipes, redirection, jobs and /proc

set -eu

cd "$(dirname "$0")/.."

if [ ! -x ./mysh ]; then
    make
fi

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
export HOME="$tmp"

./mysh <<'EOF'
pwd
cd src
ls -l | grep .c | wc -l
cd ..
echo first > demo.txt
echo second >> demo.txt
cat demo.txt
sleep 5 &
jobs
sysmon
history
exit
EOF
