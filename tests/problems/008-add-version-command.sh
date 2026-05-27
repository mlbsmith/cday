#!/bin/sh
set -eu

: "${CDAY_BIN:?CDAY_BIN is required}"
. tests/problems/testlib.sh

tmp=$(mktemp -d "${TMPDIR:-/tmp}/cday-p008.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

"$CDAY_BIN" --state-dir "$tmp/state" version > "$tmp/out"
printf 'cday 0.1.0\n' > "$tmp/expected"
assert_output "008-add-version-command stdout" "$tmp/expected" "$tmp/out"
