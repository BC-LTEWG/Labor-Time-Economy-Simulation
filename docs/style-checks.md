# Style Checks
Every pull request runs `tools/check_style.py` on the C++ lines it changes. Old lines are not checked.
Run it before pushing: `make style` (needs `clang-tidy` and `clang-format`, version 18).

- **Error**: the check turns red. Fix the line.
- **Warning**: a question for the author and the reviewer. The check stays green.

| Guide | Error | Warning |
|---|---|---|
| Names | N7–N12 upper/lower case, `k` prefix | N21 names under 3 letters; vague words and prefixes listed in N23, N24, N36, N45, N80, N102, N103 |
| Horizontal spacing | H1 tabs, spaces at the end of a line; H2–H5 spacing | H1 indentation not a multiple of four |
| Vertical spaces | V1 blank line inside a function, two blank lines in a row | V1 blank line inside a class |
| Language | L1 `auto`; L3 missing braces | L3 body on the same line as `if`, `for`, `while` |
| Files and order | F3 function defined in a header; O4 `private` before `public` | O2 include order; O3 `#define`, bare number instead of a constant |
| Code | | C1 over 80 characters; C2 comments, commented-out code; C3 functions over 60 lines |
| Not in the guide, often asked in reviews | | C-style casts, `this->` in calls, `a / b * c` or `a * b / c` without parentheses, printing instead of using the Logger |

If the type really is too long to write (L1), leave `auto`: the reviewer can still approve.

The reviewer still checks what a program cannot: whether a name says what the thing is, duplicated code, the design rules, and the model itself.
To change a check, edit `.clang-tidy` or `tools/check_style.py`.
