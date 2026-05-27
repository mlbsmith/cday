#!/bin/sh
set -eu

: "${CDAY_BIN:?CDAY_BIN is required}"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/cday-p011.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

"$CDAY_BIN" --state-dir "$tmp/state" status > "$tmp/out"
grep -q '^Progress: 0/12$' "$tmp/out"
grep -q '^Habit today: not yet$' "$tmp/out"
grep -q '^Current problem: 001-hello-world - Hello, world$' "$tmp/out"
