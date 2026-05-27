# cday

`cday` is a small C99 terminal app for daily C practice. It keeps a sequential queue of learning problems, tracks completions in append-only history, and derives the daily habit and streak from that history.

The curriculum order is inspired by the topic progression in K. N. King's *C Programming: A Modern Approach, Second Edition*: fundamentals, formatted I/O, expressions, selection, loops, basic types, arrays, functions, program organization, pointers, strings, the preprocessor, multi-file programs, structures, dynamic memory, program design, the standard library, input/output, and error handling. This project uses that concept order only; prompts and tests are original. Reference: http://knking.com/books/c2/

## Habit Model

You can complete multiple problems in one calendar day. Each accepted completion advances the curriculum cursor.

The daily habit is satisfied when at least one completion record exists for today's local date. Extra completions on the same date are useful because they move the curriculum forward, but they do not bank future streak days.

The streak is derived from unique completion dates in `.cday/history.txt`. It is not stored as source-of-truth state.

## Problem Kinds

`standalone` problems ask you to write a separate C program under `work/<problem-id>/solution.c`.

`app_patch` problems ask you to modify `cday` itself. These problems build a candidate binary at `build/cday.candidate` and test that candidate instead of overwriting the running app.

## Build

```sh
make
```

The app is built at:

```sh
build/cday
```

Strict flags are used:

```sh
-std=c99 -Wall -Wextra -pedantic -Werror
```

## Test

```sh
make test
```

`make test` runs core app regression tests only. It does not run unsolved problem acceptance tests.

Problem tests are run by:

```sh
./build/cday check
```

For a new problem, `check` may fail until you write the solution or complete the requested app patch. When `check` passes, `cday` records the completion immediately, advances to the next problem, and satisfies today's habit.

## Commands

```sh
./build/cday
./build/cday today
./build/cday next
./build/cday status
./build/cday open
./build/cday check
./build/cday sprint 3
./build/cday history
./build/cday help
./build/cday --nag
```

`history` prints completion records in append order, so the newest record is last.

`open` uses `CDAY_EDITOR`, then `EDITOR`. If neither is set, it prints the path to edit. For `app_patch` problems, `open` first explains the app change, lists the suggested edit files, identifies the first file it will open, and waits for confirmation before launching the editor.

`today`, `next`, `status`, and `check` show the current problem's acceptance criteria. For standalone problems, `open` also writes those completion conditions into the starter `solution.c` comment block when the file is first created.

`done` is no longer part of the normal workflow. It remains as a compatibility command that explains that `check` now completes passing problems.

## State Directory

By default, state is stored in:

```sh
.cday
```

Use an isolated state directory with either:

```sh
CDAY_STATE_DIR=/tmp/cday-demo ./build/cday status
```

or:

```sh
./build/cday --state-dir /tmp/cday-demo status
```

The command-line `--state-dir` option takes precedence over `CDAY_STATE_DIR`.

## Shell Startup Reminder

Add this to a shell startup file if you want a short reminder:

```sh
/path/to/cday/build/cday --nag
```

If today has no completion, it prints the current problem. If the habit is already satisfied, it prints a one-line satisfied message.

## State Files

`.cday/state.txt` is line-oriented:

```text
cursor=0
active_problem=001-hello-world
last_check_problem=
last_check_status=
last_check_digest=
```

`.cday/history.txt` is append-only and tab-separated:

```text
2026-05-16T09:04:12	complete	001-hello-world	standalone
```

The history file may contain multiple completions for the same local date.
