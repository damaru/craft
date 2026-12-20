#!/usr/bin/env python3
"""Differential test: srg vs system ripgrep on a controlled fixture tree.

Usage: python3 difftest.py [-v]
Compares stdout and exit status (sorted linewise for recursive cases).
"""
import os, shutil, subprocess, sys, tempfile

SRG = os.path.join(os.path.dirname(os.path.abspath(__file__)), "srg")
RG = shutil.which("rg")
if not RG:
    print("rg not found"); sys.exit(1)
VERBOSE = "-v" in sys.argv

SHERLOCK = (
    "For the Doctor Watsons of this world, as opposed to the Sherlock\n"
    "Holmeses, success in the province of detective work must always\n"
    "be, to a very large extent, the result of luck. Sherlock Holmes\n"
    "can extract a clew from a wisp of straw or a flake of cigar ash;\n"
    "but Doctor Watson has to have it taken out for him and dusted,\n"
    "and exhibited clearly, with a label attached.\n"
)
CRLF = (
    "For the Doctor Watsons of this world, as opposed to the Sherlock\r\n"
    "Holmeses, success in the province of detective work must always\r\n"
)

def wf(root, rel, data):
    p = os.path.join(root, rel)
    os.makedirs(os.path.dirname(p), exist_ok=True)
    mode = "wb" if isinstance(data, bytes) else "w"
    with open(p, mode) as f:
        f.write(data)

def fixture():
    root = tempfile.mkdtemp(prefix="srgdiff")
    wf(root, "sherlock", SHERLOCK)
    wf(root, "crlf", CRLF)
    wf(root, "file", "blib\n()\nblab\nfoo bar\nfoobar foo\n...\n")
    wf(root, "multi", "xxx\nabc\ndefxxxabc\ndefxxx\nxxx\n")
    wf(root, "dotall", "For the Doctor Watsons of this world, as opposed to the Sherlock\n"
                       "Holmeses, success in the province of detective work must always\n")
    wf(root, "bin.dat", b"hello\x00world\nfoo\n")
    wf(root, "pats.txt", "Sherlock\nWatson\n")
    wf(root, "many", "alpha foo\nbeta bar\ngamma foo bar\ndelta\n")
    # gitignore layout
    gd = os.path.join(root, "gitrepo")
    os.makedirs(os.path.join(gd, ".git", "info"), exist_ok=True)
    wf(gd, ".gitignore", "*.log\nbuild/\nsecret.txt\n!keep.log\n")
    wf(gd, ".ignore", "ignored.txt\n")
    wf(gd, ".rgignore", "!unignored.rg\n")
    wf(gd, "a.log", "hello log\n")
    wf(gd, "keep.log", "hello keep\n")
    wf(gd, "secret.txt", "hello secret\n")
    wf(gd, "ignored.txt", "hello ignored\n")
    wf(gd, "unignored.rg", "hello rg\n")
    wf(gd, "root.txt", "hello root\n")
    wf(gd, "src/main.c", "hello src\n")
    wf(gd, "src/lib.rs", "hello rust\n")
    wf(gd, "src/data.json", "hello json\n")
    wf(gd, "build/x.c", "hello build\n")
    wf(gd, ".hidden", "hello hidden\n")
    wf(gd, "sub/deep/a.py", "hello python\n")
    # ignore-file tests
    idir = os.path.join(root, "ig")
    wf(idir, ".not-an-ignore", "foo\n/bar\n")
    wf(idir, "bar/test", "test\n")
    wf(idir, "baz/bar/test", "test\n")
    wf(idir, "baz/baz/bar/test", "test\n")
    wf(idir, "baz/foo", "test\n")
    wf(idir, "baz/test", "test\n")
    wf(idir, "foo", "test\n")
    wf(idir, "test", "test\n")
    # glob / types tree
    gdir = os.path.join(root, "glob")
    wf(gdir, "a.rs", "needle\n")
    wf(gdir, "b.py", "needle\n")
    wf(gdir, "c.txt", "needle\n")
    wf(gdir, "d.md", "needle\n")
    wf(gdir, "sub/e.rs", "needle\n")
    wf(gdir, "sub/f.c", "needle\n")
    wf(gdir, "Makefile", "needle\n")
    wf(gdir, "x.tar.gz", "needle\n")
    wf(gdir, "file.HTML", "needle\n")
    wf(gdir, "file.html", "needle\n")
    # sizes
    sz = os.path.join(root, "sizes")
    wf(sz, "foo", "x" * 40)
    wf(sz, "bar", "x" * 60)
    wf(sz, "kfoo", "x" * 3048)
    wf(sz, "kbar", "x" * 4100)
    wf(sz, "mfoo", "x" * 1000000)
    wf(sz, "mbar", "x" * 1400000)
    # parent ignore fixtures
    par = os.path.join(root, "par")
    os.makedirs(os.path.join(par, ".git"), exist_ok=True)
    wf(par, ".gitignore", "sherlock\n")
    wf(par, "foo/sherlock", SHERLOCK)
    par2 = os.path.join(root, "par2")
    wf(par2, ".gitignore", "sherlock\n")
    os.makedirs(os.path.join(par2, "foo", ".git"), exist_ok=True)
    wf(par2, "foo/bar/sherlock", SHERLOCK)
    par3 = os.path.join(root, "par3")
    wf(par3, ".rgignore", "sherlock\n")
    os.makedirs(os.path.join(par3, "foo", ".git"), exist_ok=True)
    wf(par3, "foo/bar/sherlock", SHERLOCK)
    par4 = os.path.join(root, "par4")
    os.makedirs(os.path.join(par4, ".git"), exist_ok=True)
    wf(par4, ".gitignore", "sherlock\n")
    wf(par4, "foo/.gitignore", "watson\n")
    wf(par4, "foo/sherlock", SHERLOCK)
    wf(par4, "foo/watson", SHERLOCK)
    par5 = os.path.join(root, "par5")
    os.makedirs(os.path.join(par5, ".git"), exist_ok=True)
    wf(par5, ".gitignore", "src/invalid\n")
    wf(par5, "src/invalid", "this\n")
    wf(par5, "src/valid", "this\n")
    wf(par5, "tests/valid", "this\n")
    par6 = os.path.join(root, "par6")
    wf(par6, ".rgignore", "beta/**/*.svg\n")
    wf(par6, "alpha/a.txt", "AWS\n")
    wf(par6, "beta/x.svg", "AWS\n")
    # types fixture
    tdir = os.path.join(root, "types")
    wf(tdir, "sherlock", SHERLOCK)
    wf(tdir, "file.py", "Sherlock\n")
    wf(tdir, "file.rs", "Sherlock\n")
    wf(tdir, "file.wat", "Sherlock\n")
    return root

CASES = []
def add(label, args, cwd=None, sort=False, stdin=None, skip_stderr=True):
    CASES.append((label, args, cwd, sort, stdin))

# --- basic single-file behavior ---
add("single sherlock", ["Sherlock", "sherlock"])
add("single -n", ["-n", "Sherlock", "sherlock"])
add("single --column", ["--column", "Sherlock", "sherlock"])
add("single --column -n", ["--column", "-n", "Sherlock", "sherlock"])
add("single -o", ["-o", "Sherlock", "sherlock"])
add("single -o --column -n", ["-o", "--column", "-n", "Sherlock", "sherlock"])
add("single -ow dot", ["-ow", ".", "file"])
add("single -x alt", ["-x", "Watson|and exhibited clearly, with a label attached.", "sherlock"])
add("single -w as", ["-w", "as", "sherlock"])
add("single -w foobar foo", ["-nw", "foo", "file"])
add("single -F", ["-F", "()", "file"])
add("single -q", ["-q", "Sherlock", "sherlock"])
add("single -v", ["-v", "Sherlock", "sherlock"])
add("single -v -n", ["-v", "-n", "Sherlock", "sherlock"])
add("single -i", ["-i", "sherlock", "sherlock"])
add("single -S lower", ["-S", "sherlock", "sherlock"])
add("single -S upper", ["-S", "Sherlock", "sherlock"])
add("single -s -i", ["-s", "sherlock", "sherlock"])
add("single -r", ["-r", "FooBar", "Sherlock", "sherlock"])
add("single -r groups", ["-r", "$2, $1", "([A-Z][a-z]+) ([A-Z][a-z]+)", "sherlock"])
add("single -r named", ["-r", "$last, $first", "(?P<first>[A-Z][a-z]+) (?P<last>[A-Z][a-z]+)", "sherlock"])
add("single -r -o", ["-o", "-r", "[$0]", "Sherlock", "sherlock"])
add("single -l", ["-l", "Sherlock", "sherlock"])
add("single --files-without-match hit", ["--files-without-match", "Sherlock", "sherlock"])
add("single --files-without-match miss", ["--files-without-match", "ZZZ", "sherlock"])
add("single -c", ["-c", "Sherlock", "sherlock"])
add("single --count-matches", ["--count-matches", "Sherlock", "sherlock"])
add("single -c -v", ["-c", "-v", "Sherlock", "sherlock"])
add("single -n -m1", ["-n", "-m1", "Sherlock", "sherlock"])
add("single --heading", ["--with-filename", "--heading", "Sherlock", "sherlock"])
add("single -H", ["-H", "Sherlock", "sherlock"])
add("single --no-filename", ["--no-filename", "Sherlock", "sherlock"])
add("single -N", ["-N", "Sherlock", "sherlock"])
add("single --null -l", ["--null", "-l", "Sherlock", "sherlock"])
add("single --null -c", ["--null", "-c", "Sherlock", "sherlock"])
add("single --null -C1", ["--null", "-C1", "Sherlock", "sherlock"])
add("single -C1", ["-C1", "Sherlock", "sherlock"])
add("single -A1", ["-A1", "Sherlock", "sherlock"])
add("single -B1", ["-B1", "Sherlock", "sherlock"])
add("single -n -C1 context", ["-n", "-C1", "Sherlock", "sherlock"])
add("single --passthru", ["--passthru", "Sherlock", "sherlock"])
add("crlf search", ["-n", "Sherlock", "crlf"])
add("crlf dollar", ["-n", "Sherlock$", "crlf"])
# --- regex features ---
add("re class", ["-n", "[aeiou]+", "sherlock"])
add("re negclass", ["-n", "[^aeiou]+", "sherlock"])
add("re digit", ["-n", "[0-9]+", "sherlock"])
add("re \\d", ["-n", r"\d+", "file"])
add("re \\w", ["-n", r"\w+", "file"])
add("re anchor ^", ["-n", "^For", "sherlock"])
add("re anchor $", ["-n", "attached.$", "sherlock"])
add("re alt", ["-n", "cat|dog|Watson", "sherlock"])
add("re star", ["-n", "ab*c", "file"])
add("re plus", ["-n", "ab+c", "file"])
add("re quest", ["-n", "colou?r", "sherlock"])
add("re group", ["-n", "(ab|cd)+e", "file"])
add("re word-bnd", ["-n", r"\bfoo\b", "file"])
add("re not-word-bnd", ["-n", r"\Bfoo", "file"])
add("re range", ["-n", "[a-c]+", "file"])
add("re escape-dot", ["-n", r"a\.c", "multi"])
add("re escape-star", ["-n", r"a\*b", "file"])
add("re dotstar", ["-n", "o.*r", "sherlock"])
add("re repeat", ["-n", "a{2,4}", "file"])
add("re lazy", ["-n", "a.*?b", "file"])
add("re inline-i", ["-n", "(?i)sherlock", "sherlock"])
add("re nested", ["-n", "(a(b|c))d", "file"])
add("re optional-group", ["-n", "(ab)?c", "file"])
add("re class-short", ["-n", r"[-a-z]+", "file"])
add("re \\p{Any} dotall", ["-Un", r"detective work\p{Any}+?detective work", "sherlock"])
# --- multiline ---
add("ml overlap1", ["-n", "-U", "abc\ndef", "multi"])
add("ml overlap2", ["-n", "-U", "abc\ndef", "multi"])
add("ml dot no newline", ["-n", "-U", "of this world.+detective work", "sherlock"])
add("ml dotall", ["-n", "-U", "--multiline-dotall", "of this world.+detective work", "dotall"])
add("ml only-matching", ["-n", "-U", "--only-matching", r"Watson|Sherlock\p{Any}+?Holmes", "sherlock"])
add("ml context", ["-n", "-U", "-C1", r"detective work\p{Any}+?result of luck", "sherlock"])
# --- binary ---
add("bin explicit", ["hello", "bin.dat"])
add("bin -a", ["-a", "hello", "bin.dat"])
add("bin -c", ["-c", "hello", "bin.dat"])
add("bin --binary", ["--binary", "hello", "bin.dat"])
add("bin no-match", ["ZZZ", "bin.dat"])
# --- traversal / ignore ---
G = "gitrepo"
add("tree --files", ["--files", "."], cwd=G, sort=True)
add("tree --files --hidden", ["--hidden", "--files", "."], cwd=G, sort=True)
add("tree search hello", ["-n", "--no-heading", "hello", "."], cwd=G, sort=True)
add("tree search -i", ["-i", "-n", "--no-heading", "HELLO", "."], cwd=G, sort=True)
add("tree search -l", ["-l", "hello", "."], cwd=G, sort=True)
add("tree search -v", ["-v", "-n", "--no-heading", "hello", "."], cwd=G, sort=True)
add("tree --no-ignore", ["--no-ignore", "-l", "hello", "."], cwd=G, sort=True)
add("tree --no-ignore-vcs", ["--no-ignore-vcs", "-l", "hello", "."], cwd=G, sort=True)
add("tree count", ["-c", "hello", "."], cwd=G, sort=True)
add("tree max-depth 1", ["--max-depth", "1", "-l", "hello", "."], cwd=G, sort=True)
add("tree max-depth 0", ["--max-depth", "0", "-l", "hello", "."], cwd=G, sort=True)
add("tree glob rs", ["-g", "*.rs", "-l", "hello", "."], cwd=G, sort=True)
add("tree glob neg", ["-g", "!*.rs", "-l", "hello", "."], cwd=G, sort=True)
add("tree glob brace", ["-g", "*.{rs,c}", "-l", "hello", "."], cwd=G, sort=True)
add("tree iglob", ["--iglob", "*.RS", "-l", "hello", "."], cwd=G, sort=True)
add("tree type rust", ["-t", "rust", "-l", "hello", "."], cwd=G, sort=True)
add("tree type not rust", ["-T", "rust", "-l", "hello", "."], cwd=G, sort=True)
add("tree type py", ["-t", "py", "-l", "hello", "."], cwd=G, sort=True)
add("tree max-filesize", ["--max-filesize", "10", "-l", "hello", "."], cwd=G, sort=True)
add("ignore-file rel", ["--ignore-file", ".not-an-ignore", "-l", "test"], cwd="ig", sort=True)
add("ignore-file inside baz", ["--ignore-file", "../.not-an-ignore", "-l", "test"], cwd="ig/baz", sort=True)
add("ignore-file precedence", ["--ignore-file", ".not-an-ignore", "test"], cwd="ig", sort=True)
add("heading multi default", ["-j1", "--heading", "Sherlock"], cwd="headroot", sort=True)
# add extra files for heading test in main later
add("glob dir rs", ["-g", "*.rs", "-l", "needle", "."], cwd="glob", sort=True)
add("glob dir neg", ["-g", "!*.rs", "-l", "needle", "."], cwd="glob", sort=True)
add("glob dir brace", ["-g", "*.{rs,c}", "-l", "needle", "."], cwd="glob", sort=True)
add("glob dir iglob", ["--iglob", "*.RS", "-l", "needle", "."], cwd="glob", sort=True)
add("glob dir star-star", ["-g", "sub/**", "-l", "needle", "."], cwd="glob", sort=True)
add("glob dir type rust", ["-t", "rust", "-l", "needle", "."], cwd="glob", sort=True)
add("glob dir type not rust", ["-T", "rust", "-l", "needle", "."], cwd="glob", sort=True)
add("glob dir type py+c", ["-t", "py", "-t", "c", "-l", "needle", "."], cwd="glob", sort=True)

add("single -r -o", ["-o", "-r", "$1", r"of (\w+)", "sherlock"])
add("count matches the", ["--count-matches", "the", "sherlock"])
add("count matches inverted", ["--count-matches", "--invert-match", "Sherlock", "sherlock"])
add("count only matching", ["--count", "--only-matching", "the", "sherlock"])
add("include-zero", ["--count", "--include-zero", "nada", "sherlock"])
add("include-zero override", ["--count", "--include-zero", "--no-include-zero", "nada", "sherlock"])
add("vimgrep", ["--vimgrep", "Sherlock|Watson", "sherlock"])
add("vimgrep -N", ["--vimgrep", "-N", "Sherlock|Watson", "sherlock"])
add("vimgrep -N --no-column", ["--vimgrep", "-N", "--no-column", "Sherlock|Watson", "sherlock"])
add("vimgrep -U", ["-n", "-U", "--vimgrep", r"Watson|Sherlock\p{Any}+?Holmes", "sherlock"])
add("types rust", ["-t", "rust", "Sherlock"], cwd="types", sort=True)
add("types all", ["-t", "all", "Sherlock"], cwd="types", sort=True)
add("types -T rust", ["-T", "rust", "Sherlock"], cwd="types", sort=True)
add("types -T all", ["-T", "all", "Sherlock"], cwd="types", sort=True)
add("types clear", ["--type-clear", "rust", "-t", "rust", "Sherlock"], cwd="types", sort=True)
add("types add", ["--type-add", "wat:*.wat", "-t", "wat", "Sherlock"], cwd="types", sort=True)
add("types add compose", ["--type-add", "wat:*.wat", "--type-add", "combo:include:wat,py", "-t", "combo", "Sherlock"], cwd="types", sort=True)
add("glob-not", ["-G", "*.rs", "Sherlock"], cwd="types", sort=True)
add("glob-not negated", ["-G", "!*.py", "Sherlock"], cwd="types", sort=True)
add("glob-not long", ["--glob-not", "*.rs", "Sherlock"], cwd="types", sort=True)
add("glob-case-insensitive", ["--glob-case-insensitive", "--glob", "*.html", "needle"], cwd="glob", sort=True)
add("glob-case-sensitive-html", ["--glob", "*.html", "needle"], cwd="glob", sort=True)
add("iglob html", ["--iglob", "*.HTML", "needle"], cwd="glob", sort=True)
add("max-filesize 50", ["--max-filesize", "50", "--files"], cwd="sizes", sort=True)
add("max-filesize 4K", ["--max-filesize", "4K", "--files"], cwd="sizes", sort=True)
add("max-filesize 1M", ["--max-filesize", "1M", "--files"], cwd="sizes", sort=True)
add("max-filesize 45k err", ["--max-filesize", "45k"], cwd="sizes")
add("max-filesize overflow", ["--max-filesize", "34359738368G"], cwd="sizes")
add("files no path", ["--files"], cwd="glob", sort=True)
add("tree files no path", ["--files"], cwd=G, sort=True)

add("parent gitignore", ["Sherlock"], cwd="par/foo")
add("parent gitignore stop", ["Sherlock"], cwd="par2/foo/bar")
add("parent rgignore no stop", ["Sherlock"], cwd="par3/foo/bar")
add("no-ignore-parent", ["--no-ignore-parent", "Sherlock"], cwd="par4/foo")
add("parent ignore multiroot", ["--files-with-matches", "this", "src", "tests"], cwd="par5", sort=True)
add("parent rgignore multiroot", ["--files-with-matches", "AWS", "alpha", "beta"], cwd="par6", sort=True)
add("parent rgignore multiroot rev", ["--files-with-matches", "AWS", "beta", "alpha"], cwd="par6", sort=True)

add("o multiple same line", ["-on", "Watsons|Sherlock", "sherlock"])
add("context two groups", ["-n", "-C1", "Sherlock|attached", "sherlock"])
add("heading context", ["-j1", "--heading", "-C1", "Sherlock", "sherlock"])
add("max-count context", ["-n", "-m1", "-A1", "Sherlock", "sherlock"])
add("files-without recursive", ["--files-without-match", "-l", "Sherlock", "."], cwd="types", sort=True)
add("files-without null", ["--files-without-match", "--null", "Sherlock", "."], cwd="types", sort=True)
add("multi explicit files", ["Sherlock", "sherlock", "crlf"], sort=True)
add("multi explicit files no heading", ["-n", "Sherlock", "sherlock", "crlf"], sort=True)
add("explicit hidden", ["-n", "hello", ".hidden"], cwd=G)
add("dot slash dir", ["-l", "Sherlock", "./"], sort=True)
add("e patterns", ["-e", "Watson", "-e", "attached", "-n", "sherlock"])
add("f patterns", ["-f", "pats.txt", "-n", "sherlock"])
add("f patterns count", ["-f", "pats.txt", "-c", "sherlock"])
add("x whole line", ["-x", "delta", "many"])
add("w punctuation", ["-w", "foo", "-n", "many"])
add("v blank lines", ["-v", "^$", "-n", "many"])
add("u unrestricted", ["-uu", "hello", "."], cwd=G, sort=True)
add("uuu binary", ["-uuu", "hello", "."], cwd=G, sort=True)
add("glob star-star", ["-g", "**/*.rs", "-l", "needle", "."], cwd="glob", sort=True)
add("glob sub-star", ["-g", "sub/**", "-l", "needle", "."], cwd="glob", sort=True)
add("glob class", ["-g", "[ab].*", "-l", "needle", "."], cwd="glob", sort=True)
add("glob question", ["-g", "?.rs", "-l", "needle", "."], cwd="glob", sort=True)
add("unmatched path rc", ["ZZZ", "sherlock"])
add("nonexistent path", ["foo", "no-such-file"])
add("multiline stdin", ["-n", "-U", "abc|def", "-"], stdin=b"xxx\nabc\ndef\n")
# stdin
add("stdin dash", ["-n", "Sherlock", "-"], stdin=SHERLOCK.encode())
add("stdin no path -", ["-c", "Sherlock", "-"], stdin=SHERLOCK.encode())

def run(root):
    wf(root, "headroot/sherlock", SHERLOCK)
    wf(root, "headroot/foo", "Sherlock Holmes lives on Baker Street.\n")
    passed = failed = 0
    for label, args, cwd, sort, stdin in CASES:
        d = root if cwd is None else os.path.join(root, cwd)
        try:
            if stdin is None:
                p1 = subprocess.run([SRG] + args, capture_output=True, timeout=30, cwd=d, stdin=subprocess.DEVNULL)
                p2 = subprocess.run([RG] + args, capture_output=True, timeout=30, cwd=d, stdin=subprocess.DEVNULL)
            else:
                p1 = subprocess.run([SRG] + args, capture_output=True, timeout=30, cwd=d, input=stdin)
                p2 = subprocess.run([RG] + args, capture_output=True, timeout=30, cwd=d, input=stdin)
        except subprocess.TimeoutExpired:
            print(f"TIMEOUT {label}"); failed += 1; continue
        o1 = p1.stdout.decode("utf-8", "replace")
        o2 = p2.stdout.decode("utf-8", "replace")
        if sort:
            o1 = "\n".join(sorted(o1.splitlines()))
            o2 = "\n".join(sorted(o2.splitlines()))
        rc_ok = (p1.returncode == p2.returncode) or (p1.returncode != 0 and p2.returncode != 0)
        ok = (o1 == o2) and rc_ok
        if ok:
            passed += 1
            if VERBOSE: print(f"ok    {label}")
        else:
            failed += 1
            print(f"FAIL  {label}  (rc srg={p1.returncode} rg={p2.returncode})")
            if o1 != o2:
                l1 = o1.splitlines(); l2 = o2.splitlines()
                shown = 0
                for i in range(max(len(l1), len(l2))):
                    a = l1[i] if i < len(l1) else "<missing>"
                    b = l2[i] if i < len(l2) else "<missing>"
                    if a != b:
                        print(f"      srg: {a!r}")
                        print(f"      rg : {b!r}")
                        shown += 1
                        if shown >= 6: break
            if p1.stderr and not p2.stderr:
                print(f"      srg stderr: {p1.stderr.decode('utf-8','replace')[:200]!r}")
            if False:
                pass
    print("----")
    print(f"pass={passed} fail={failed}")
    return 1 if failed else 0

if __name__ == "__main__":
    root = fixture()
    rc = run(root)
    shutil.rmtree(root, ignore_errors=True)
    sys.exit(rc)
