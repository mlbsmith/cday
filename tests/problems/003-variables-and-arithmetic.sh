#!/bin/sh
set -eu

: "${CDAY_EXE:?CDAY_EXE is required}"
. tests/problems/testlib.sh

tmp=$(mktemp -d "${TMPDIR:-/tmp}/cday-p003.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

printf '7 days = 10080 minutes\n' > "$tmp/expected"
"$CDAY_EXE" > "$tmp/actual"

assert_output "003-variables-and-arithmetic stdout" "$tmp/expected" "$tmp/actual"
