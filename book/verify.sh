#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BOOK_DIR="$ROOT_DIR/book"
SAFEC_BIN="${SAFEC_BIN:-$ROOT_DIR/compiler/build/safec}"

python3 - "$ROOT_DIR" "$BOOK_DIR" "$SAFEC_BIN" <<'PY'
import os
import re
import subprocess
import sys
from pathlib import Path

root = Path(sys.argv[1])
book = Path(sys.argv[2])
safec = Path(sys.argv[3])

errors = []
warnings = []

# 1. Check all markdown files for broken internal links and example sync
md_files = sorted(p for p in book.glob("*.md") if p.name != "todo.md")
referenced_examples = set()

link_re = re.compile(r"\[[^\]]+\]\(([^)]+\.md)\)")
example_block_re = re.compile(
    r"\(`(book/examples/[^`]+\.sc)`\)[^\n]*\n\s*\n```safec\n(.*?)\n```",
    re.DOTALL,
)
any_example_ref_re = re.compile(r"`(book/examples/[^`]+\.sc)`")

for md in md_files:
    text = md.read_text(encoding="utf-8")

    # Internal .md links
    for m in link_re.finditer(text):
        target = m.group(1)
        if "://" in target:
            continue
        target_path = (md.parent / target).resolve()
        if not target_path.exists():
            errors.append(f"{md.name}: broken link -> {target}")

    # Every referenced example file must exist
    for m in any_example_ref_re.finditer(text):
        rel = m.group(1)
        referenced_examples.add(rel)
        if not (root / rel).exists():
            errors.append(f"{md.name}: missing example file {rel}")

    # Every example block must match its standalone .sc file verbatim
    for m in example_block_re.finditer(text):
        rel, block = m.group(1), m.group(2)
        ex_path = root / rel
        if ex_path.exists():
            actual = ex_path.read_text(encoding="utf-8").rstrip("\n")
            expected = block.rstrip("\n")
            if actual != expected:
                errors.append(f"{md.name}: code block out of sync with {rel}")

# 2. Every standalone example must be referenced in a chapter
all_examples = sorted(book.glob("examples/*/*.sc"))
for ex in all_examples:
    rel = ex.relative_to(root).as_posix()
    if rel not in referenced_examples:
        errors.append(f"unreferenced example file: {rel}")

# 3. Retired-syntax lint on all example files
retired_patterns = [
    (re.compile(r"^\s*#\s*(include|define|ifdef|ifndef|if|endif)\b", re.M), "C preprocessor directive"),
    (re.compile(r"\bfn\s+@"), "retired `fn @` syntax (use `comptime fn` or `macro`)"),
    (re.compile(r"\bswitch\s*\("), "retired `switch` syntax (use `match`)"),
    (re.compile(r"\binclude\(\s*\"std/"), "quoted std import (use bare `include(std/...)`)"),
]

for ex in all_examples:
    src = ex.read_text(encoding="utf-8")
    rel = ex.relative_to(root).as_posix()
    for pat, msg in retired_patterns:
        if pat.search(src):
            errors.append(f"{rel}: {msg}")

# 4. Parse-check with safec --parse-only if binary is available
# Known M4b parser limitation: comparison expressions inside `holds(...)` hypothesis parameter types.
known_m4b_parse_xfail = {
    "book/examples/ch-10/hypothesis.sc",
    "book/examples/ch-10.1/05_absurd_and_hypotheses.sc",
}

if safec.exists() and os.access(safec, os.X_OK):
    passed = 0
    xfail = 0
    for ex in all_examples:
        rel = ex.relative_to(root).as_posix()
        proc = subprocess.run(
            [str(safec), "--parse-only", str(ex)],
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
        )
        if proc.returncode == 0:
            passed += 1
        elif rel in known_m4b_parse_xfail:
            xfail += 1
            warnings.append(f"xfail (M4b parser holds() param): {rel}")
        else:
            errors.append(f"safec --parse-only failed on {rel}:\n{proc.stderr.strip()}")
    print(f"Parser check: {passed} passed, {xfail} xfail (of {len(all_examples)} examples)")
else:
    warnings.append(f"safec binary not found at {safec}; skipped --parse-only check")

print(f"Checked {len(md_files)} markdown files and {len(all_examples)} standalone examples.")
for w in warnings:
    print(f"NOTE: {w}")

if errors:
    print("\nFAILURES:", file=sys.stderr)
    for e in errors:
        print(f"  - {e}", file=sys.stderr)
    sys.exit(1)

print("OK: all book checks passed.")
PY
