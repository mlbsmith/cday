#!/bin/sh
set -eu

: "${CDAY_EXE:?CDAY_EXE is required}"
. tests/problems/testlib.sh

tmp=$(mktemp -d "${TMPDIR:-/tmp}/cday-p001.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

printf 'hello, world\n' > "$tmp/expected"
"$CDAY_EXE" > "$tmp/actual"

assert_output "001-hello-world stdout" "$tmp/expected" "$tmp/actual"
