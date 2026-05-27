#!/bin/sh
set -eu

: "${CDAY_EXE:?CDAY_EXE is required}"
. tests/problems/testlib.sh

tmp=$(mktemp -d "${TMPDIR:-/tmp}/cday-p005.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

{
    printf 'item        price\n'
    printf 'notebook     2.50\n'
    printf 'pencil       0.75\n'
    printf 'total        3.25\n'
} > "$tmp/expected"

"$CDAY_EXE" > "$tmp/actual"
assert_output "005-formatted-output stdout" "$tmp/expected" "$tmp/actual"
