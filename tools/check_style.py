#!/usr/bin/env python3
"""Check the C++ lines that a change adds against docs/cpp-style-guide.md.

Usage: make style, or python3 tools/check_style.py [BASE]    (default: origin/main)

Errors fail the check. Warnings do not: the reviewer decides.
docs/style-checks.md lists the rules. Needs clang-tidy and clang-format, version 18.
"""
from __future__ import annotations

import os
import re
import shutil
import subprocess
import sys
import xml.etree.ElementTree as ElementTree
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

CODE_PATHS = (
    "src/*.cpp", "header/*.h", "test/*.cpp", ":!header/Eigen", ":!header/doctest.h",
)
COMPILER_FLAGS = ("-xc++", "-std=c++17", "-Iheader")
MAX_LINE_LENGTH = 80
# Only spacing inside a line is used; line breaks and indentation stay as written.
SPACING_STYLE = (
    "{BasedOnStyle: LLVM, ColumnLimit: 0, IndentWidth: 4, PointerAlignment: Middle,"
    " ReferenceAlignment: Left, AlignTrailingComments: {Kind: Leave},"
    " SpacesInLineCommentPrefix: {Minimum: 0, Maximum: -1}, SortIncludes: Never}"
)
TIDY_FINDING = re.compile(
    r"^(?P<path>\S.*?):(?P<line>\d+):\d+: (?P<level>warning|error): "
    r"(?P<text>.*) \[(?P<check>[^\]]+)\]$"
)
TIDY_RULES = {
    "readability-identifier-naming": "N7-N12",
    "readability-braces-around-statements": "L3",
    "readability-magic-numbers": "O3",
    "readability-identifier-length": "N21",
    "google-readability-casting": "Google style",
}
FUNCTION_SIZE = "readability-function-size"
NAME_WORDS = (
    (r"(?:data|info|value|item|object|thing|stuff|te?mp|flag|status|type|misc)", "N23"),
    (r"(?:the|my)_\w+|\w+_(?:obj|var|list|struct)", "N24"),
    (r"(?:num|nr|n)_\w+", "N36"),
    (r"p_\w+|\w+_(?:ptr|ref)", "N45"),
    (r"(?:process|handle|manage|perform|execute|do)_\w+", "N80"),
    (r"(?:current|now|new|old)_\w+", "N102, N103"),
)
TYPE = r"(?:std::[\w:]+|[A-Z]\w*[a-z]\w*|int|long|size_t|float|double|bool|char|void)"
DECLARED_NAME = re.compile(
    rf"(?:^|[(,])\s*(?:(?:const|static|unsigned) )*{TYPE}(?:<.*>)?(?: const)?\s*[*&]?\s*"
    r"(?:\b\w+::)?\b(?P<name>[a-z]\w*)(?=\s*(?:[=;,){(]|$))"
)
CONTROL = r"(?:if|else|for|while|do|switch|catch|return)\b"
findings: set[tuple[str, int, str, str]] = set()


def report(path: str, line: int, level: str, text: str) -> None:
    findings.add((path, line, level, text))


def run(*command: str) -> subprocess.CompletedProcess[str]:
    return subprocess.run(command, capture_output=True, text=True, encoding="utf-8")


def find_tool(name: str) -> str:
    tool = shutil.which(f"{name}-18") or shutil.which(name)
    if not tool:
        sys.exit(f"{name} not found; install version 18")
    return tool


def get_added_lines(base: str) -> dict[str, set[int]]:
    diff = run("git", "diff", "-U0", "--no-renames", "--merge-base", base, "--", *CODE_PATHS)
    if diff.returncode:
        sys.exit(diff.stderr)
    added: dict[str, set[int]] = {}
    path = ""
    for line in diff.stdout.splitlines():
        if line.startswith("+++ "):
            path = line[6:]
        elif match := re.match(r"@@ -\S+ \+(\d+)(?:,(\d+))? @@", line):
            first, count = int(match[1]), int(match[2] or 1)
            if count:
                added.setdefault(path, set()).update(range(first, first + count))
    return added


def strip_strings_and_comments(text: str) -> str:
    text = re.sub(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', '""', text)
    return re.sub(r"/\*.*?\*/|//.*|/\*.*", "", text)


def check_spaces_and_length(path: str, number: int, text: str) -> None:
    if re.match(r"\s*\t", text):
        report(path, number, "error", "tab: indent with four spaces (H1)")
    elif (len(text) - len(text.lstrip(" "))) % 4:
        report(path, number, "warning", "indentation is not a multiple of four (H1)")
    if text != text.rstrip():
        report(path, number, "error", "space at the end of the line (H1)")
    if len(text) > MAX_LINE_LENGTH:
        report(path, number, "warning", f"{len(text)} characters, limit is about 80 (C1)")


def check_blank_line(path: str, number: int, lines: list[str]) -> None:
    before = lines[number - 2] if number > 1 else ""
    if not before.strip():
        report(path, number, "error", "two blank lines in a row (V1)")
    after = next((line for line in lines[number:] if line.strip()), "")
    if after[:1] not in (" ", "\t"):
        return
    if path.endswith(".cpp"):
        report(path, number, "error", "blank line inside a function (V1)")
    else:
        report(path, number, "warning", "blank line inside a class: is it needed? (V1)")


def check_comment(path: str, number: int, text: str) -> None:
    match = re.search(r"//(.*)|/\*(.*)", re.sub(r'"(?:\\.|[^"\\])*"', '""', text))
    if not match:
        return
    if re.search(r"[;{}]\s*$", match[1] or match[2] or ""):
        report(path, number, "warning", "commented-out code: remove it (C2)")
    else:
        report(path, number, "warning", "comment: can a clear name replace it? (C2)")


def check_code(path: str, number: int, lines: list[str]) -> None:
    code = strip_strings_and_comments(lines[number - 1])
    if re.search(r"\bauto\b", code):
        report(path, number, "error", "auto: write the type (L1)")
    if re.match(rf"\s*(?:}}\s*)?{CONTROL}.*\{{.*\S.*\}}\s*$", code):
        report(path, number, "warning", "put the statement on its own line (L3)")
    if re.match(r"\s*#\s*define\b", code):
        report(path, number, "warning", "#define: use a const in Constants.h (O3)")
    if re.search(r"\bstd::c(?:out|err)\b|\bprintf\b", code) and not re.search(
        r"(?:main|Logger)\.(?:cpp|h)$", path
    ):
        report(path, number, "warning", "print: use the Logger")
    if re.search(r"\bthis->\w+\(", code):
        report(path, number, "warning", "this-> is not needed for a call")
    factor = r"[\w.:>-]+(?:\(\))?"
    if re.search(rf"[/%] {factor} [*/%] |\* {factor} [/%] ", code):
        report(path, number, "warning", "group the factors with parentheses")
    check_name_words(path, number, code)
    if path.endswith(".h"):
        check_header_code(path, number, lines, code)


def check_name_words(path: str, number: int, code: str) -> None:
    for match in DECLARED_NAME.finditer(code):
        name = match["name"]
        is_function = code[match.end() :].lstrip().startswith("(")
        for pattern, rule in NAME_WORDS:
            if re.fullmatch(pattern, name) and (is_function or rule != "N80"):
                report(path, number, "warning", f"name '{name}' says little ({rule})")


def check_header_code(path: str, number: int, lines: list[str], code: str) -> None:
    earlier = [strip_strings_and_comments(line) for line in lines[: number - 1]]
    if re.match(r"\s*public\s*:", code):
        for line in reversed(earlier):
            if re.match(r"\s*(?:class|struct)\b[^;]*$", line):
                break
            if re.match(r"\s*(?:private|protected)\s*:", line):
                report(path, number, "error", "public section goes first (O4)")
                break
    has_body = re.search(r"\)[\w\s]*(?::[^:;{][^;{]*)?\{", code)
    is_template = any("template" in line for line in earlier[-8:])
    if has_body and not is_template and not re.match(rf"\s*(?:}}\s*)?{CONTROL}", code):
        report(path, number, "error", "define the function in the .cpp file (F3)")


def get_include_key(path: str, line: str) -> tuple[int, str] | None:
    match = re.match(r'\s*#\s*include\s*([<"])([^>"]+)[>"]', line)
    if not match:
        return None
    name = match[2]
    if Path(name).stem == Path(path).stem:
        group = 0
    elif name.startswith("Eigen/") or name == "doctest.h":
        group = 3
    elif match[1] == '"':
        group = 4
    else:
        group = 1 if name.endswith(".h") else 2
    return group, name.lower()


def check_include_order(path: str, added: set[int], lines: list[str]) -> None:
    includes = [
        (number, key)
        for number, line in enumerate(lines, 1)
        if (key := get_include_key(path, line))
    ]
    for (_, previous), (number, key) in zip(includes, includes[1:]):
        if number in added and key < previous:
            report(path, number, "warning", "include order (O2)")


def check_text(path: str, added: set[int]) -> None:
    lines = Path(path).read_text(encoding="utf-8", errors="replace").split("\n")
    for number in sorted(added):
        text = lines[number - 1].rstrip("\r")
        check_spaces_and_length(path, number, text)
        if text.strip():
            check_comment(path, number, text)
            check_code(path, number, lines)
        else:
            check_blank_line(path, number, lines)
    check_include_order(path, added, lines)


def check_spacing(path: str, added: set[int]) -> None:
    ranges = [f"--lines={number}:{number}" for number in sorted(added)]
    result = run(
        find_tool("clang-format"), f"--style={SPACING_STYLE}",
        "--output-replacements-xml", *ranges, path,
    )
    if result.returncode:
        sys.exit(result.stderr)
    source = Path(path).read_bytes()
    fixes: dict[int, list[tuple[int, int, str]]] = {}
    for change in ElementTree.fromstring(result.stdout.encode()).iter("replacement"):
        start = int(change.attrib["offset"])
        end = start + int(change.attrib["length"])
        line_start = source.rfind(b"\n", 0, start) + 1
        before = source[line_start:start].decode()
        after = source[end:].split(b"\n", 1)[0].decode()
        if is_spacing_rule(before, source[start:end].decode(), change.text or "", after):
            number = source.count(b"\n", 0, start) + 1
            fixes.setdefault(number, []).append((start, end, change.text or ""))
    for number in added & fixes.keys():
        line_start = source.rfind(b"\n", 0, fixes[number][0][0]) + 1
        line = source[line_start:].split(b"\n", 1)[0]
        for start, end, text in reversed(fixes[number]):
            line = line[: start - line_start] + text.encode() + line[end - line_start :]
        report(path, number, "error", f"spacing: write `{line.decode().strip()}` (H)")


def is_spacing_rule(before: str, old: str, new: str, after: str) -> bool:
    """Skip what the guide has no rule for: line ends, comments, braces, casts, `:`."""
    if "\n" in old + new or not before.strip() or not after.strip() or "//" in before:
        return False
    is_cast = before.endswith(")") and not new
    return not (before.endswith("{") or after.startswith(("}", ":")) or is_cast)


def check_with_clang_tidy(path: str, added: set[int]) -> None:
    result = run(find_tool("clang-tidy"), "--quiet", path, "--", *COMPILER_FLAGS)
    function_line = 0
    for line in result.stdout.splitlines():
        size = re.search(r"note: (\d+) lines including whitespace", line)
        if size and added & set(range(function_line, function_line + int(size[1]) + 1)):
            text = f"function of {size[1]} lines: can it be split? (C3)"
            report(path, function_line, "warning", text)
        match = TIDY_FINDING.match(line)
        if not match:
            continue
        number, check = int(match["line"]), match["check"].split(",")[0]
        if check == "clang-diagnostic-error":
            where = f"{os.path.relpath(match['path'])}:{number}"
            report(path, 1, "error", f"does not compile: {where}: {match['text']}")
        elif check == FUNCTION_SIZE:
            function_line = number
        elif number in added:
            text = f"{match['text']} ({TIDY_RULES.get(check, check)})"
            report(path, number, match["level"], text)


def check_file(path: str, added: set[int]) -> None:
    check_text(path, added)
    check_spacing(path, added)
    if not path.startswith("test/"):
        check_with_clang_tidy(path, added)


def main() -> int:
    root = run("git", "rev-parse", "--show-toplevel").stdout.strip()
    os.chdir(root)
    base = sys.argv[1] if len(sys.argv) > 1 else "origin/main"
    added_lines = get_added_lines(base)
    with ThreadPoolExecutor(max_workers=os.cpu_count()) as pool:
        list(pool.map(check_file, added_lines, added_lines.values()))
    for path, line, level, text in sorted(findings):
        print(f"{path}:{line}: {level}: {text}")
        if os.environ.get("GITHUB_ACTIONS"):
            print(f"::{level} file={path},line={line}::{text}")
    errors = sum(level == "error" for _, _, level, _ in findings)
    print(f"{errors} errors, {len(findings) - errors} warnings")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
