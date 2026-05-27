#!/bin/sh
set -eu

: "${CDAY_BIN:?CDAY_BIN is required}"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/cday-p010.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

"$CDAY_BIN" --state-dir "$tmp/state" find 010-add-current-problem-search > "$tmp/out"
grep -q '010-add-current-problem-search' "$tmp/out"
grep -q 'Add current problem search' "$tmp/out"
