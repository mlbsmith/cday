#!/bin/sh
set -eu

: "${CDAY_BIN:?CDAY_BIN is required}"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/cday-p009.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

mkdir -p "$tmp/state"
{
    printf 'cursor=8\n'
    printf 'active_problem=009-add-list-command\n'
    printf 'last_check_problem=\n'
    printf 'last_check_status=\n'
    printf 'last_check_digest=\n'
} > "$tmp/state/state.txt"

"$CDAY_BIN" --state-dir "$tmp/state" list > "$tmp/out"
grep -q '009-add-list-command' "$tmp/out"
grep -q '010-add-current-problem-search' "$tmp/out"
grep -q '011-improve-status-format' "$tmp/out"
if grep -q '001-hello-world' "$tmp/out"; then
    exit 1
fi
grep -q '^cursor=8$' "$tmp/state/state.txt"
