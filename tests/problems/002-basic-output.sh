#!/bin/sh
set -eu

: "${CDAY_EXE:?CDAY_EXE is required}"
. tests/problems/testlib.sh

tmp=$(mktemp -d "${TMPDIR:-/tmp}/cday-p002.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

printf 'C day\n"practice"\nbackslash: \\\n' > "$tmp/expected"
"$CDAY_EXE" > "$tmp/actual"

assert_output "002-basic-output stdout" "$tmp/expected" "$tmp/actual"
