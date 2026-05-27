#!/bin/sh
set -eu

repo=$(pwd)
BIN=${CDAY_BIN:-"$repo/build/cday"}
case "$BIN" in
    /*) ;;
    *) BIN="$repo/$BIN" ;;
esac

tmp=$(mktemp -d "${TMPDIR:-/tmp}/cday-isolation.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

state_a="$tmp/state-a"
state_b="$tmp/state-b"
mkdir -p "$state_a" "$state_b"

{
    printf 'cursor=2\n'
    printf 'active_problem=003-variables-and-arithmetic\n'
    printf 'last_check_problem=\n'
    printf 'last_check_status=\n'
    printf 'last_check_digest=\n'
} > "$state_a/state.txt"

"$BIN" --state-dir "$state_a" status > "$tmp/a.out"
grep -q '^Current problem: 003-variables-and-arithmetic - Variables and arithmetic$' "$tmp/a.out"

"$BIN" --state-dir "$state_b" status > "$tmp/b.out"
grep -q '^Current problem: 001-hello-world - Hello, world$' "$tmp/b.out"

CDAY_STATE_DIR="$state_a" "$BIN" status > "$tmp/env.out"
grep -q '^Current problem: 003-variables-and-arithmetic - Variables and arithmetic$' "$tmp/env.out"

CDAY_STATE_DIR="$state_a" "$BIN" --state-dir "$state_b" status > "$tmp/override.out"
grep -q '^Current problem: 001-hello-world - Hello, world$' "$tmp/override.out"
