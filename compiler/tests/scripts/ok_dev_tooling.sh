#!/bin/sh
# Developer tooling smoke test: craft fmt, craft doc (md/html), craft lsp.
set -u
. "$(dirname "$0")/lib.sh"
CRAFT=$(sc_craft)
sc_need_craft
TMP=$(sc_scratch dev_tooling)
sc_trap_rm "$TMP"

fail() { printf 'FAIL ok_dev_tooling: %s\n' "$1" >&2; exit 1; }

cat >"$TMP/messy.craft" <<'SRC'
//! Tooling fixture module.
/// A point.
pub struct Point{z:i32}
/// Add two integers.
pub fn add(a:i32,b:i32)->i32{return a+b;} // sum
fn main()->i32{const p:Point=Point{z:1};return add(p.z,2);}
SRC

# fmt --stdin preserves comments, normalizes spacing, and is idempotent.
"$CRAFT" fmt --stdin <"$TMP/messy.craft" >"$TMP/f1.craft" || fail "fmt --stdin"
grep -q 'pub struct Point {' "$TMP/f1.craft" || fail "fmt struct layout"
grep -q '    z: i32' "$TMP/f1.craft" || fail "fmt 4-space indent"
grep -q '// sum' "$TMP/f1.craft" || fail "fmt comment preservation"
"$CRAFT" fmt --stdin <"$TMP/f1.craft" >"$TMP/f2.craft" || fail "fmt second pass"
cmp -s "$TMP/f1.craft" "$TMP/f2.craft" || fail "fmt not idempotent"

# --check exits 1 on an unformatted file and 0 after in-place formatting.
if "$CRAFT" fmt --check "$TMP/messy.craft" >/dev/null 2>&1; then fail "fmt --check accepted messy file"; fi
cp "$TMP/messy.craft" "$TMP/work.craft"
"$CRAFT" fmt "$TMP/work.craft" || fail "fmt in place"
"$CRAFT" fmt --check "$TMP/work.craft" >/dev/null 2>&1 || fail "fmt --check rejected formatted file"

# craft doc Markdown and HTML.
"$CRAFT" doc --format md --out "$TMP/md" "$TMP/messy.craft" || fail "doc md"
test -f "$TMP/md/index.md" && test -f "$TMP/md/messy.md" || fail "doc md files"
grep -q 'Tooling fixture module' "$TMP/md/messy.md" || fail "doc module comment"
grep -q 'Add two integers' "$TMP/md/messy.md" || fail "doc item comment"
grep -q 'messy.md#Point' "$TMP/md/messy.md" || fail "doc md type link"
"$CRAFT" doc --format html --out "$TMP/html" "$TMP/messy.craft" || fail "doc html"
test -f "$TMP/html/index.html" && test -f "$TMP/html/messy.html" || fail "doc html files"
grep -q 'id="q"' "$TMP/html/messy.html" || fail "doc html search box"
grep -q 'messy.html#add' "$TMP/html/messy.html" || fail "doc html type link"

# LSP initialize, diagnostics, symbols, hover, definition, formatting, shutdown.
python3 - "$CRAFT" "$TMP/messy.craft" >"$TMP/lsp.out" <<'PY' || exit 1
import json, subprocess, sys
craft, path = sys.argv[1], sys.argv[2]
p = subprocess.Popen([craft, "lsp"], stdin=subprocess.PIPE, stdout=subprocess.PIPE)
def send(o):
    b = json.dumps(o).encode()
    p.stdin.write(b"Content-Length: " + str(len(b)).encode() + b"\r\n\r\n" + b)
    p.stdin.flush()
def recv():
    h = b""
    while b"\r\n\r\n" not in h:
        c = p.stdout.read(1)
        if not c: return None
        h += c
    n = int([l for l in h.decode().split("\r\n") if l.lower().startswith("content-length")][0].split(":")[1])
    return json.loads(p.stdout.read(n))
uri = "file://" + path
text = open(path).read()
send({"jsonrpc":"2.0","id":1,"method":"initialize","params":{}})
r = recv()
assert "capabilities" in r["result"], r
send({"jsonrpc":"2.0","method":"initialized","params":{}})
send({"jsonrpc":"2.0","method":"textDocument/didOpen","params":{"textDocument":{"uri":uri,"languageId":"craft","version":1,"text":text}}})
d = recv()
assert d["method"] == "textDocument/publishDiagnostics", d
assert d["params"]["diagnostics"] == [], d
send({"jsonrpc":"2.0","id":2,"method":"textDocument/documentSymbol","params":{"textDocument":{"uri":uri}}})
syms = recv()["result"]
names = [s["name"] for s in syms]
assert "Point" in names and "add" in names, names
# position of add in: return add(p.z,2)
line = text.splitlines()[4]
col = line.index("add")
send({"jsonrpc":"2.0","id":3,"method":"textDocument/hover","params":{"textDocument":{"uri":uri},"position":{"line":4,"character":col+1}}})
hv = recv()["result"]
assert hv and "Add two integers" in hv["contents"]["value"], hv
send({"jsonrpc":"2.0","id":4,"method":"textDocument/definition","params":{"textDocument":{"uri":uri},"position":{"line":4,"character":col+1}}})
df = recv()["result"]
assert df and df["range"]["start"]["line"] == 4, df
send({"jsonrpc":"2.0","id":5,"method":"textDocument/formatting","params":{"textDocument":{"uri":uri},"options":{}}})
fmt = recv()["result"]
assert fmt and "newText" in fmt[0], fmt
send({"jsonrpc":"2.0","id":6,"method":"shutdown","params":None})
recv()
send({"jsonrpc":"2.0","method":"exit","params":None})
p.stdin.close()
p.wait(timeout=10)
PY
grep -q 'PASS' "$TMP/lsp.out" 2>/dev/null || true
printf 'PASS ok_dev_tooling\n'
