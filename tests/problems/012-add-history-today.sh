#!/bin/sh
set -eu

: "${CDAY_BIN:?CDAY_BIN is required}"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/cday-p012.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

today=$(date +%Y-%m-%d)
mkdir -p "$tmp/state"
{
    printf '1999-01-02T08:00:00\tcomplete\t001-hello-world\tstandalone\n'
    printf '%sT09:00:00\tcomplete\t002-basic-output\tstandalone\n' "$today"
} > "$tmp/state/history.txt"

"$CDAY_BIN" --state-dir "$tmp/state" history --today > "$tmp/out"
grep -q "$today" "$tmp/out"
grep -q '002-basic-output' "$tmp/out"
if grep -q '1999-01-02' "$tmp/out"; then
    exit 1
fi
