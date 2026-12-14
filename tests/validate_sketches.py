#!/usr/bin/env python3
"""Structural checks for the arduino-exercises sketch layout.

Rules (see the top-level README, "Layout"):
  * every top-level directory (except tests/ and .github/) is a sketch
    folder and contains <folder-name>/<folder-name>.ino
  * each sketch defines setup() and loop()
  * each sketch folder has a README.md
  * the top-level README.md exists and is a real README, not the old
    one-line stub
  * backtick-quoted serial examples in each sketch's README.md and in the
    top-level README.md Serial column stay in sync with the sketch's .ino
    via SERIAL_EXAMPLE_LITERALS

Stdlib only. Exit 0 when everything passes, 1 otherwise.
"""

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
IGNORED_DIRS = {"tests", ".github", ".git"}

# Contract mapping each sketch with backtick-quoted serial examples (in its
# own README.md or the top-level README.md Serial column) to the literal
# substrings that must appear in <sketch>/<sketch>.ino. Any sketch with a
# backticked serial example not listed here fails validation so new examples
# cannot silently bypass drift detection.
SERIAL_EXAMPLE_LITERALS = {
    "analogRead": {
        "2.31v read on pin 17": ("v read on pin ", "readPIN"),
    },
    "potentiometerRead": {
        "4.32, redPin set to HIGH: above 4.1v!": (
            "redPin set to HIGH",
            "above 4.1v",
        ),
    },
    "serialMonitorInput": {
        "Blinking N times...": ("Blinking ", " times..."),
    },
    "stringRead": {
        'Sorry, I don\'t know the colour "..."': (
            "Sorry, I don't know the colour",
        ),
        "Blinking red...": ("Blinking red...",),
    },
}

_BACKTICK_RE = re.compile(r"`([^`]+)`")
_SERIAL_BULLET_RE = re.compile(r"^\s*[-*]\s+\*\*Serial\*\*", re.IGNORECASE)
_ANY_BULLET_RE = re.compile(r"^\s*[-*]\s+")
_PRINTS_EXAMPLE_RE = re.compile(r"\bprints\s+`([^`]+)`", re.IGNORECASE)
_SERIAL_API_SPAN_RE = re.compile(r"`Serial\.[A-Za-z_][A-Za-z0-9_]*\([^`]*\)`")
_NO_SERIAL_RE = re.compile(r"\bno\s+serial\b", re.IGNORECASE)
_LINK_TEXT_RE = re.compile(r"\[([^\]]+)\]\([^)]+\)")


def _display_path(path):
    try:
        return path.resolve().relative_to(ROOT).as_posix()
    except ValueError:
        return path.as_posix()


def parse_readme_serial_examples(readme_path):
    """Return [(example, source, raw_line), ...] from a sketch README.md."""
    if not readme_path.is_file():
        return []

    rel = _display_path(readme_path)
    lines = readme_path.read_text(encoding="utf-8", errors="replace").splitlines()
    examples = []
    in_serial_bullet = False

    for lineno, line in enumerate(lines, start=1):
        stripped = line.strip()
        if _SERIAL_BULLET_RE.match(line):
            in_serial_bullet = True
        elif not stripped or stripped.startswith("#") or _ANY_BULLET_RE.match(line):
            in_serial_bullet = False

        source = f"{rel}:{lineno}"
        if in_serial_bullet:
            for match in _BACKTICK_RE.finditer(line):
                examples.append((match.group(1), source, stripped))
            continue

        prints_matches = _PRINTS_EXAMPLE_RE.findall(line)
        if prints_matches:
            for example in prints_matches:
                examples.append((example, source, stripped))
            continue

        line_no_api = _SERIAL_API_SPAN_RE.sub("", line)
        if (
            re.search(r"\bserial\b", line_no_api, re.IGNORECASE)
            and not _NO_SERIAL_RE.search(line_no_api)
        ):
            for match in _BACKTICK_RE.finditer(line_no_api):
                examples.append((match.group(1), source, stripped))

    return examples


def parse_top_level_serial_examples(readme_path):
    """Return {sketch: [(example, source, raw_line), ...]} from README.md."""
    if not readme_path.is_file():
        return {}

    rel = _display_path(readme_path)
    lines = readme_path.read_text(encoding="utf-8", errors="replace").splitlines()
    by_sketch = {}
    sketch_col = None
    serial_col = None

    for lineno, line in enumerate(lines, start=1):
        stripped = line.strip()
        if not stripped.startswith("|"):
            if sketch_col is not None:
                break
            continue

        cells = [c.strip() for c in stripped.strip("|").split("|")]
        if sketch_col is None:
            lowered = [c.lower() for c in cells]
            for idx, heading in enumerate(lowered):
                if heading == "sketch":
                    sketch_col = idx
                elif heading.startswith("serial"):
                    serial_col = idx
            if sketch_col is None or serial_col is None:
                sketch_col = None
                serial_col = None
            continue

        # Skip the markdown separator row (e.g. | --- | --- |).
        if all(set(c) <= {"-", ":", " "} for c in cells):
            continue

        if max(sketch_col, serial_col) >= len(cells):
            continue

        sketch_cell = cells[sketch_col]
        link_match = _LINK_TEXT_RE.search(sketch_cell)
        sketch_name = link_match.group(1).strip() if link_match else sketch_cell.strip("` ")
        serial_cell = cells[serial_col]
        source = f"{rel}:{lineno}"

        for match in _BACKTICK_RE.finditer(serial_cell):
            by_sketch.setdefault(sketch_name, []).append(
                (match.group(1), source, stripped)
            )

    return by_sketch


def check_serial_examples(sketch, ino_src, readme_path, top_level_examples=()):
    """Verify README serial examples for one sketch against SERIAL_EXAMPLE_LITERALS."""
    found = []
    examples = parse_readme_serial_examples(readme_path) + list(top_level_examples)
    contract = SERIAL_EXAMPLE_LITERALS.get(sketch)

    if not examples:
        if contract:
            for example in contract:
                found.append(
                    f"{sketch}: SERIAL_EXAMPLE_LITERALS entry {example!r} "
                    f"not found in {sketch}/README.md or README.md"
                )
        return found

    if contract is None:
        for example, source, raw_line in examples:
            found.append(
                f"{sketch}: unguarded README serial example {example!r} "
                f"({source}: {raw_line}) — add {sketch!r} to SERIAL_EXAMPLE_LITERALS"
            )
        return found

    seen = set()
    for example, source, raw_line in examples:
        if example not in contract:
            found.append(
                f"{sketch}: unguarded README serial example {example!r} "
                f"({source}: {raw_line}) — add it to SERIAL_EXAMPLE_LITERALS[{sketch!r}]"
            )
            continue
        seen.add(example)
        for literal in contract[example]:
            if literal not in ino_src:
                found.append(
                    f"{sketch}: missing literal {literal!r} in {sketch}/{sketch}.ino "
                    f"for serial example {example!r} ({source}: {raw_line})"
                )

    for example in contract:
        if example not in seen:
            found.append(
                f"{sketch}: SERIAL_EXAMPLE_LITERALS entry {example!r} "
                f"not found in {sketch}/README.md or README.md"
            )

    return found


def find_problem(dirs, ino, top_level_serial_examples=()):
    """Check one sketch folder. Returns a new list of problem strings."""
    found = []
    if not ino.is_file():
        found.append(f"{dirs}/: expected {dirs}/{dirs}.ino")
        return found

    src = ino.read_text(encoding="utf-8", errors="replace")
    if not re.search(r"^\s*void\s+setup\s*\(\s*\)", src, re.M):
        found.append(f"{dirs}: missing void setup()")
    if not re.search(r"^\s*void\s+loop\s*\(\s*\)", src, re.M):
        found.append(f"{dirs}: missing void loop()")

    sketch_readme = ROOT / dirs / "README.md"
    if not sketch_readme.is_file():
        found.append(f"{dirs}/: missing README.md")
    else:
        found += check_serial_examples(
            dirs, src, sketch_readme, top_level_serial_examples
        )
    return found


def main():
    problems = []

    readme = ROOT / "README.md"
    top_level_serial = {}
    if not readme.is_file():
        problems.append("README.md: missing")
    else:
        text = readme.read_text(encoding="utf-8", errors="replace")
        if len(text.strip()) < 200 or "respository" in text:
            problems.append("README.md: still the one-line stub")
        top_level_serial = parse_top_level_serial_examples(readme)

    sketches = []
    for entry in sorted(ROOT.iterdir()):
        if not entry.is_dir() or entry.name in IGNORED_DIRS:
            continue
        ino = entry / f"{entry.name}.ino"
        if not ino.is_file():
            # A directory that is not a sketch folder — say so explicitly
            # (e.g. a forgotten nested folder from the old layout).
            problems.append(
                f"{entry.name}/: not a sketch folder (no {entry.name}/{entry.name}.ino)"
            )
            continue
        sketches.append(entry.name)
        problems += find_problem(
            entry.name, ino, top_level_serial.get(entry.name, ())
        )

    for sketch in sorted(set(SERIAL_EXAMPLE_LITERALS) - set(sketches)):
        problems.append(
            f"{sketch}: listed in SERIAL_EXAMPLE_LITERALS but no sketch folder exists"
        )

    if problems:
        print("validate_sketches: FAILED")
        for p in problems:
            print(f"  - {p}")
        return 1

    print(f"validate_sketches: OK ({len(sketches)} sketches: {', '.join(sketches)})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
