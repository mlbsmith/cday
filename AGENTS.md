# cday Agent Notes

- This is a C99 terminal application.
- Keep code portable, readable, and simple.
- Do not add external dependencies, package managers, databases, network calls, ncurses, JSON, or SQLite.
- Build with strict warnings: `-std=c99 -Wall -Wextra -pedantic -Werror`.
- Keep state and history formats line-oriented, append-friendly, and easy to test with shell scripts.
- Core app tests must pass with `make test`.
- Problem acceptance tests may fail when the user has not solved the current problem.
- Do not copy copyrighted exercise text, project text, answers, or long excerpts from K. N. King's book.
- Preserve the multiple-problems-per-day model: extra same-day completions advance the curriculum but do not bank future streak days.
- Derive streaks from completion history; do not store streak as source-of-truth state.
- Preserve `--state-dir PATH` and `CDAY_STATE_DIR` support so tests can isolate state.
