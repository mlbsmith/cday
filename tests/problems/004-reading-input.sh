#!/bin/sh
set -eu

: "${CDAY_EXE:?CDAY_EXE is required}"
. tests/problems/testlib.sh

tmp=$(mktemp -d "${TMPDIR:-/tmp}/cday-p004.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

printf 'first: 8\nsecond: 13\nsum: 21\n' > "$tmp/expected1"
printf '8 13\n' | "$CDAY_EXE" > "$tmp/actual1"
assert_output "004-reading-input with input: 8 13" "$tmp/expected1" "$tmp/actual1"

printf 'first: -5\nsecond: 3\nsum: -2\n' > "$tmp/expected2"
printf -- '-5 3\n' | "$CDAY_EXE" > "$tmp/actual2"
assert_output "004-reading-input with input: -5 3" "$tmp/expected2" "$tmp/actual2"
