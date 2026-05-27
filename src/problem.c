#include <string.h>

#include "problem.h"

static const Problem problems[] = {
    {
        1,
        "001-hello-world",
        PROBLEM_STANDALONE,
        2,
        "c-fundamentals",
        "Hello, world",
        "main, printf, newline, return status",
        "micro",
        5,
        "Write a C program that prints exactly \"hello, world\" followed by a newline.",
        "Standard output must be exactly one line: `hello, world` followed by a newline. The program must exit successfully.",
        "work/001-hello-world/solution.c",
        "tests/problems/001-hello-world.sh",
        ""
    },
    {
        2,
        "002-basic-output",
        PROBLEM_STANDALONE,
        2,
        "c-fundamentals",
        "Basic output",
        "multiple printf calls, string literals, escape sequences",
        "micro",
        8,
        "Write a program that uses more than one printf call to produce a precise three-line output.",
        "Standard output must be exactly three lines: line 1 `C day`, line 2 `\"practice\"`, line 3 is `backslash:` followed by one space and one backslash character. Each line must end with a newline.",
        "work/002-basic-output/solution.c",
        "tests/problems/002-basic-output.sh",
        ""
    },
    {
        3,
        "003-variables-and-arithmetic",
        PROBLEM_STANDALONE,
        2,
        "variables-and-arithmetic",
        "Variables and arithmetic",
        "int, assignment, arithmetic expressions",
        "micro",
        10,
        "Write a program that stores a day count in an int, computes the equivalent number of minutes, and prints the required result.",
        "Standard output must be exactly `7 days = 10080 minutes` followed by a newline.",
        "work/003-variables-and-arithmetic/solution.c",
        "tests/problems/003-variables-and-arithmetic.sh",
        ""
    },
    {
        4,
        "004-reading-input",
        PROBLEM_STANDALONE,
        3,
        "formatted-input",
        "Reading input",
        "scanf, integer input, formatted output",
        "small",
        12,
        "Write a program that reads two integers from standard input and prints each value plus their sum using the labels in the test.",
        "For input `8 13`, print `first: 8`, `second: 13`, and `sum: 21` on separate lines. Also handle negative values such as `-5 3`.",
        "work/004-reading-input/solution.c",
        "tests/problems/004-reading-input.sh",
        ""
    },
    {
        5,
        "005-formatted-output",
        PROBLEM_STANDALONE,
        3,
        "formatted-output",
        "Formatted output",
        "field width, precision, printf conversion specifications",
        "small",
        12,
        "Write a program that prints a tiny receipt with aligned columns and fixed two-decimal prices.",
        "Standard output must be exactly four aligned lines: `item        price`, `notebook     2.50`, `pencil       0.75`, and `total        3.25`.",
        "work/005-formatted-output/solution.c",
        "tests/problems/005-formatted-output.sh",
        ""
    },
    {
        6,
        "006-selection-classifier",
        PROBLEM_STANDALONE,
        5,
        "selection-statements",
        "Selection classifier",
        "if, else, comparison operators",
        "small",
        15,
        "Write a program that reads one integer and classifies it as negative, zero, small positive (1 through 9), or large positive (10 or more).",
        "Print exactly one classification line: `negative`, `zero`, `small positive`, or `large positive` for the tested inputs.",
        "work/006-selection-classifier/solution.c",
        "tests/problems/006-selection-classifier.sh",
        ""
    },
    {
        7,
        "007-loop-table",
        PROBLEM_STANDALONE,
        6,
        "loops",
        "Loop table",
        "for, repeated output, simple tables",
        "small",
        15,
        "Write a program that reads a positive limit and prints a table of values from 1 through that limit.",
        "For input `4`, print a header `n square cube`, then rows for 1 through 4 with each number, its square, and its cube separated by single spaces.",
        "work/007-loop-table/solution.c",
        "tests/problems/007-loop-table.sh",
        ""
    },
    {
        8,
        "008-add-version-command",
        PROBLEM_APP_PATCH,
        5,
        "selection-statements",
        "Add a version command",
        "argc, argv, strcmp, selection",
        "small",
        15,
        "Modify cday so `cday version` prints a stable version string and exits successfully.",
        "`cday version` must print exactly `cday 0.1.0` followed by a newline and return success.",
        "",
        "tests/problems/008-add-version-command.sh",
        "src/command.c,src/ui.c,include/app.h"
    },
    {
        9,
        "009-add-list-command",
        PROBLEM_APP_PATCH,
        8,
        "arrays",
        "Add a list command",
        "arrays, loops, sequential output",
        "small",
        20,
        "Modify cday so `cday list` prints several upcoming problem ids and titles without changing progress.",
        "`cday list` must read the current cursor and include upcoming problems starting with `009-add-list-command`, including `010-add-current-problem-search` and `011-improve-status-format`, without changing progress.",
        "",
        "tests/problems/009-add-list-command.sh",
        "src/command.c,src/problem.c,src/ui.c,include/problem.h,include/ui.h"
    },
    {
        10,
        "010-add-current-problem-search",
        PROBLEM_APP_PATCH,
        9,
        "functions",
        "Add current problem search",
        "functions, arrays, search",
        "small",
        20,
        "Add a user-facing way to search for a problem by id, backed by a small helper in the problem module.",
        "`cday find 010-add-current-problem-search` must print that problem id and its title.",
        "",
        "tests/problems/010-add-current-problem-search.sh",
        "src/command.c,src/problem.c,include/problem.h"
    },
    {
        11,
        "011-improve-status-format",
        PROBLEM_APP_PATCH,
        9,
        "functions-and-formatting",
        "Improve status format",
        "functions, formatted output, stable labels",
        "small",
        20,
        "Refine `cday status` so its progress and habit fields are clearer while preserving script-friendly labels.",
        "`cday status` must include stable labels for `Progress`, `Habit today`, and the current problem.",
        "",
        "tests/problems/011-improve-status-format.sh",
        "src/ui.c,src/state.c,include/ui.h"
    },
    {
        12,
        "012-add-history-today",
        PROBLEM_APP_PATCH,
        22,
        "input-output",
        "Add history today filter",
        "file I/O, history filtering, command arguments",
        "medium",
        25,
        "Modify `cday history --today` so it prints only completion records whose local date is today.",
        "`cday history --today` must include today's completion records and exclude older completion records.",
        "",
        "tests/problems/012-add-history-today.sh",
        "src/command.c,src/state.c,src/ui.c,include/state.h"
    }
};

const Problem *problem_all(size_t *count)
{
    if (count != 0) {
        *count = problem_count();
    }
    return problems;
}

size_t problem_count(void)
{
    return sizeof(problems) / sizeof(problems[0]);
}

const Problem *problem_at_cursor(int cursor)
{
    if (cursor < 0 || (size_t)cursor >= problem_count()) {
        return 0;
    }

    return &problems[cursor];
}

const Problem *problem_find_by_id(const char *id)
{
    size_t i;

    if (id == 0) {
        return 0;
    }

    for (i = 0; i < problem_count(); i++) {
        if (strcmp(problems[i].id, id) == 0) {
            return &problems[i];
        }
    }

    return 0;
}

int problem_index_by_id(const char *id)
{
    size_t i;

    if (id == 0) {
        return -1;
    }

    for (i = 0; i < problem_count(); i++) {
        if (strcmp(problems[i].id, id) == 0) {
            return (int)i;
        }
    }

    return -1;
}

const char *problem_kind_name(ProblemKind kind)
{
    if (kind == PROBLEM_STANDALONE) {
        return "standalone";
    }

    return "app_patch";
}
