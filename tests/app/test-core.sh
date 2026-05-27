#!/bin/sh
set -eu

repo=$(pwd)
BIN=${CDAY_BIN:-"$repo/build/cday"}
case "$BIN" in
    /*) ;;
    *) BIN="$repo/$BIN" ;;
esac

tmp=$(mktemp -d "${TMPDIR:-/tmp}/cday-core.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

"$BIN" --state-dir "$tmp/state" help > "$tmp/help.out"
grep -q '^Usage: cday' "$tmp/help.out"
grep -q 'complete and advance when it passes' "$tmp/help.out"
grep -q 'cday --nag' "$tmp/help.out"

"$BIN" --state-dir "$tmp/state" today > "$tmp/today.out"
grep -q '^Problem: 001-hello-world - Hello, world$' "$tmp/today.out"
grep -q '^Kind: standalone$' "$tmp/today.out"
grep -q '^Acceptance:$' "$tmp/today.out"
grep -q 'hello, world' "$tmp/today.out"
grep -q '^Test script: tests/problems/001-hello-world.sh$' "$tmp/today.out"
grep -q '^Today'"'"'s completed: 0$' "$tmp/today.out"
grep -q '^Daily habit: not yet$' "$tmp/today.out"

"$BIN" --state-dir "$tmp/state" > "$tmp/default.out"
grep -q '^Problem: 001-hello-world - Hello, world$' "$tmp/default.out"

"$BIN" --state-dir "$tmp/state" next > "$tmp/next.out"
grep -q '^Problem: 001-hello-world - Hello, world$' "$tmp/next.out"

"$BIN" --state-dir "$tmp/state" status > "$tmp/status.out"
grep -q '^Total completed: 0$' "$tmp/status.out"
grep -q '^Total available: 12$' "$tmp/status.out"
grep -q '^Current problem: 001-hello-world - Hello, world$' "$tmp/status.out"
grep -q '^Last check: none$' "$tmp/status.out"

"$BIN" --state-dir "$tmp/state" history > "$tmp/history.out"
grep -q '^Completion history (newest last):$' "$tmp/history.out"
grep -q '^No completions yet.$' "$tmp/history.out"

"$BIN" --state-dir "$tmp/state" --nag > "$tmp/nag.out"
grep -q 'daily habit not yet satisfied' "$tmp/nag.out"

"$BIN" --state-dir "$tmp/state" done > "$tmp/done.out"
grep -q 'done is no longer needed' "$tmp/done.out"

mkdir -p "$tmp/run"
(
    cd "$tmp/run"
    CDAY_EDITOR= EDITOR= "$BIN" --state-dir "$tmp/state-open" open > "$tmp/open.out"
)
test -f "$tmp/run/work/001-hello-world/solution.c"
grep -q 'solution.c' "$tmp/open.out"
grep -q 'Completion conditions:' "$tmp/run/work/001-hello-world/solution.c"
grep -q 'hello, world' "$tmp/run/work/001-hello-world/solution.c"

mkdir -p "$tmp/app-state"
{
    printf 'cursor=8\n'
    printf 'active_problem=009-add-list-command\n'
    printf 'last_check_problem=\n'
    printf 'last_check_status=\n'
    printf 'last_check_digest=\n'
} > "$tmp/app-state/state.txt"
CDAY_EDITOR= EDITOR= "$BIN" --state-dir "$tmp/app-state" open < /dev/null > "$tmp/app-open.out"
grep -q '^App patch problem$' "$tmp/app-open.out"
grep -q '^Opening: src/command.c$' "$tmp/app-open.out"
grep -q '^Why: this is the first suggested edit file' "$tmp/app-open.out"
grep -q '^Editor prompt: skipped because stdin is not interactive.$' "$tmp/app-open.out"
grep -q '^Path: src/command.c$' "$tmp/app-open.out"

mkdir -p "$tmp/solve/work/001-hello-world"
ln -s "$repo/tests" "$tmp/solve/tests"
ln -s "$repo/include" "$tmp/solve/include"
cat > "$tmp/solve/work/001-hello-world/solution.c" <<'EOF'
#include <stdio.h>

int main(void)
{
    printf("hello, world\n");
    return 0;
}
EOF

(
    cd "$tmp/solve"
    "$BIN" --state-dir "$tmp/solve-state" check > "$tmp/check-pass.out"
)
grep -q '^Check: pass$' "$tmp/check-pass.out"
grep -q '^Completed problem$' "$tmp/check-pass.out"
grep -q '^-----------------$' "$tmp/check-pass.out"
grep -q '^Completed: 001-hello-world$' "$tmp/check-pass.out"
grep -q '^Next problem$' "$tmp/check-pass.out"
grep -q '^------------$' "$tmp/check-pass.out"
grep -q '^Problem: 002-basic-output - Basic output$' "$tmp/check-pass.out"
grep -q '^cursor=1$' "$tmp/solve-state/state.txt"
grep -q '001-hello-world' "$tmp/solve-state/history.txt"
