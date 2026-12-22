#!/usr/bin/env python3
"""gen-tests.py — regenerate ext-tests/tests.md.

Lists every test case: c-tests rows are read from the existing test
files (`// source:` header); the planned areas list their full upstream
selection.  Destination names are `ok_<stem>.sc`; on a stem collision
within an area the parent directory is prefixed, then a numeric suffix.

Usage: python3 ext-tests/gen-tests.py   (writes ext-tests/tests.md)
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(ROOT)

GCC = "refs/rust/src/gcc/gcc/testsuite"
LLVM = "refs/rust/src/llvm-project/clang/test"
ZIG = "refs/zig/test"


def rel(path):
    return os.path.relpath(path, REPO)


def walk(area, roots, exts):
    """Yield (src_relpath, stem, parent) for files under roots."""
    for root in roots:
        full = os.path.join(REPO, root)
        for dirpath, _dirs, files in os.walk(full):
            for f in sorted(files):
                stem, ext = os.path.splitext(f)
                if exts and ext not in exts:
                    continue
                src = os.path.join(dirpath, f)
                parent = os.path.basename(dirpath)
                if parent == os.path.basename(full):
                    parent = ""
                yield src, stem, parent


def names(pairs):
    """Assign unique ok_<stem>.sc destinations; prefix parent dir on
    collision, then a counter."""
    used = {}
    out = []
    for src, stem, parent in pairs:
        base = "ok_" + stem
        cand = base
        if cand in used:
            cand = "ok_" + (parent + "_" if parent else "") + stem
        n = 2
        while cand in used:
            cand = f"{base}_{n}"
            n += 1
        used[cand] = src
        out.append((src, parent, stem, cand + ".craft"))
    return out


def review_map(area):
    """Map destination stem -> first word of its `// review:` directive."""
    out = {}
    adir = os.path.join(ROOT, area)
    if not os.path.isdir(adir):
        return out
    for f in os.listdir(adir):
        if not f.endswith(".craft"):
            continue
        review = "todo"
        with open(os.path.join(adir, f), encoding="utf-8", errors="replace") as fh:
            for line in fh:
                if not line.startswith("//"):
                    break
                if line.startswith("// review:"):
                    val = line[len("// review:"):].strip()
                    review = val.split()[0] if val else "todo"
        out[f[:-3]] = review
    return out


def table(rows, provenance, area):
    reviews = review_map(area)
    lines = [
        "| Test case | Provenance | Source file | Destination file | Review |",
        "|---|---|---|---|---|",
    ]
    for src, _parent, _stem, dest in sorted(rows, key=lambda r: r[3]):
        name = os.path.basename(dest)[:-3]
        review = reviews.get(name, "todo")
        lines.append(
            f"| {name} | {provenance} | {rel(src)} | {area}/{dest} | {review} |"
        )
    return lines


def main():
    out = []
    w = out.append
    w("# ext-tests — test index")
    w("")
    w("Every test case in ext-tests, with provenance, upstream source file and")
    w("destination file(s).  Regenerate with `python3 ext-tests/gen-tests.py`.")
    w("")
    w("Existing tests are translations on disk; planned areas list their full")
    w("upstream selection (destination names are the planned `ok_<stem>.sc`,")
    w("parent-directory prefixed on stem collisions).  Selection criteria:")
    w("`survey.md`.")
    w("")

    # --- c-tests (existing) --------------------------------------------
    w("## c-tests — c-testsuite port (220 cases, done)")
    w("")
    w("Provenance: `c-testsuite` (refs/c-testsuite, the portable C test suite;")
    w("upstream of it the GNU C testsuite).  All cases are `ok_` (exit-0)")
    w("translations in check mode.  `.crafti` files are interface-dump goldens.")
    w("")
    w("| Test case | Provenance | Source file | Destination file(s) | Review |")
    w("|---|---|---|---|---|")
    for f in sorted(os.listdir(os.path.join(ROOT, "c-tests"))):
        if not re.match(r"ok_.*\.sc$", f):
            continue
        name = f[:-3]
        src = ""
        review = "todo"
        with open(os.path.join(ROOT, "c-tests", f)) as fh:
            for line in fh:
                if not line.startswith("//"):
                    break
                if line.startswith("// source:"):
                    src = line[len("// source:"):].strip()
                elif line.startswith("// review:"):
                    val = line[len("// review:"):].strip()
                    review = val.split()[0] if val else "todo"
        dst = f"c-tests/{f}"
        if os.path.exists(os.path.join(ROOT, "c-tests", name + ".crafti")):
            dst += f", c-tests/{name}.sci"
        w(f"| {name} | c-testsuite | {src} | {dst} | {review} |")
    w("")

    # --- gcc-torture -----------------------------------------------------
    w("## gcc-torture — gcc.c-torture/execute (1926 planned)")
    w("")
    rows = names(list(walk("gcc-torture", [GCC + "/gcc.c-torture/execute"], {".c"})))
    out.extend(table(rows, "gcc.c-torture", "gcc-torture"))
    w("")

    # --- gcc-dg ----------------------------------------------------------
    w("## gcc-dg — gcc.dg cpp + format (757 planned)")
    w("")
    rows = names(list(walk("gcc-dg", [GCC + "/gcc.dg/cpp", GCC + "/gcc.dg/format"], {".c"})))
    out.extend(table(rows, "gcc.dg", "gcc-dg"))
    w("")

    # --- clang-c ---------------------------------------------------------
    w("## clang-c — clang/test C + Parser + Sema (1424 planned)")
    w("")
    rows = names(list(walk("clang-c", [LLVM + "/C", LLVM + "/Parser", LLVM + "/Sema"], {".c"})))
    out.extend(table(rows, "clang", "clang-c"))
    w("")

    # --- chibicc ---------------------------------------------------------
    w("## chibicc — chibicc test/ (41 cases)")
    w("")
    rows = names(list(walk("chibicc", ["refs/chibicc/test"], {".c"})))
    out.extend(table(rows, "chibicc", "chibicc"))
    w("")

    # --- 8cc -------------------------------------------------------------
    w("## 8cc — 8cc test/ (43 cases)")
    w("")
    rows = names(list(walk("8cc", ["refs/8cc/test"], {".c"})))
    out.extend(table(rows, "8cc", "8cc"))
    w("")

    # --- tinycc ----------------------------------------------------------
    w("## tinycc — TinyCC tests/tests2 (151 cases)")
    w("")
    rows = names(list(walk("tinycc", ["refs/tinycc/tests/tests2"], {".c"})))
    out.extend(table(rows, "tinycc", "tinycc"))
    w("")

    # --- gcc-compile -----------------------------------------------------
    w("## gcc-compile — gcc.c-torture/compile (2017 cases)")
    w("")
    rows = names(list(walk("gcc-compile", [GCC + "/gcc.c-torture/compile"], {".c"})))
    out.extend(table(rows, "gcc.c-torture", "gcc-compile"))
    w("")

    # --- zig-tests -------------------------------------------------------
    w("## zig-tests — zig/test behavior + safety + errors + c (1303 planned)")
    w("")
    pairs = (
        list(walk("zig-tests", [ZIG + "/behavior"], {".zig"}))
        + list(walk("zig-tests", [ZIG + "/safety", ZIG + "/errors"], set()))
        + list(walk("zig-tests", [ZIG + "/c"], {".zig"}))
    )
    rows = names(pairs)
    out.extend(table(rows, "zig", "zig-tests"))
    w("")

    with open(os.path.join(ROOT, "tests.md"), "w") as fh:
        fh.write("\n".join(out) + "\n")
    counts = {}
    for line in out:
        m = re.match(r"\| \S+ \| (\S+) \|", line)
        if m:
            counts[m.group(1)] = counts.get(m.group(1), 0) + 1
    print("tests.md rows per provenance:", counts, file=sys.stderr)


if __name__ == "__main__":
    main()