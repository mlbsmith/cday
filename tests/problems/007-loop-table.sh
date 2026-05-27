#!/bin/sh
set -eu

: "${CDAY_EXE:?CDAY_EXE is required}"
. tests/problems/testlib.sh

tmp=$(mktemp -d "${TMPDIR:-/tmp}/cday-p007.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

{
    printf 'n square cube\n'
    printf '1 1 1\n'
    printf '2 4 8\n'
    printf '3 9 27\n'
    printf '4 16 64\n'
} > "$tmp/expected"

printf '4\n' | "$CDAY_EXE" > "$tmp/actual"
assert_output "007-loop-table with input: 4" "$tmp/expected" "$tmp/actual"
