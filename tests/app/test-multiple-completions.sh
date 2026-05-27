#!/bin/sh
set -eu

repo=$(pwd)
BIN=${CDAY_BIN:-"$repo/build/cday"}
case "$BIN" in
    /*) ;;
    *) BIN="$repo/$BIN" ;;
esac

tmp=$(mktemp -d "${TMPDIR:-/tmp}/cday-multi.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

state="$tmp/state"
today=$(date +%Y-%m-%d)
mkdir -p "$state"
{
    printf '%sT09:00:00\tcomplete\t001-hello-world\tstandalone\n' "$today"
    printf '%sT09:05:00\tcomplete\t002-basic-output\tstandalone\n' "$today"
} > "$state/history.txt"

"$BIN" --state-dir "$state" status > "$tmp/status.out"
grep -q '^Total completed: 2$' "$tmp/status.out"
grep -q '^Today'"'"'s completed: 2$' "$tmp/status.out"
grep -q '^Daily habit: satisfied$' "$tmp/status.out"
grep -q '^Streak: 1$' "$tmp/status.out"
