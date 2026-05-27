#!/bin/sh
set -eu

: "${CDAY_EXE:?CDAY_EXE is required}"
. tests/problems/testlib.sh

tmp=$(mktemp -d "${TMPDIR:-/tmp}/cday-p006.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

printf 'negative\n' > "$tmp/expected"
printf -- '-4\n' | "$CDAY_EXE" > "$tmp/actual"
assert_output "006-selection-classifier with input: -4" "$tmp/expected" "$tmp/actual"

printf 'zero\n' > "$tmp/expected"
printf '0\n' | "$CDAY_EXE" > "$tmp/actual"
assert_output "006-selection-classifier with input: 0" "$tmp/expected" "$tmp/actual"

printf 'small positive\n' > "$tmp/expected"
printf '7\n' | "$CDAY_EXE" > "$tmp/actual"
assert_output "006-selection-classifier with input: 7" "$tmp/expected" "$tmp/actual"

printf 'large positive\n' > "$tmp/expected"
printf '42\n' | "$CDAY_EXE" > "$tmp/actual"
assert_output "006-selection-classifier with input: 42" "$tmp/expected" "$tmp/actual"
