#!/bin/sh
# LE-C2: an enum payload is a value, so it must be emitted as one.
#
# Every payload below is a *non-literal* — a local binding, a `str`, and a
# struct value — because those are the kinds the old payload text builder got
# wrong: it printed a local by its source spelling (`.Num = y` for a C
# declaration `int32_t l_y`) and a `str` as a bare C string (`.Text = "hi"`
# for a `sc_str` field).  Both made the emitted C fail to compile, so the
# program has to be built, linked and run for this to mean anything.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_variant_payload)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_variant_payload_value: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_variant_payload_value: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/vp.craft" <<'EOF'
use io = cinclude("stdio.h");

struct P { a: i32, b: i32 }
enum E { Dot, Num(i32), Text(str), Pt(P) }

fn mk(x: i32) -> E {
    var y: i32 = x * 2;
    if x == 1 { return E.Num(y); }
    if x == 2 { return E.Text("hi"); }
    var p: P;
    p.a = x;
    p.b = x + 1;
    return E.Pt(p);
}

fn main() -> i32 {
    var e: E = mk(1);
    match e {
        E.Num(n) => { io.printf("num %d\n", n); }
        _ => { io.printf("other\n"); }
    }
    var t: E = mk(2);
    match t {
        E.Text(s) => { io.printf("text %s\n", s); }
        _ => { io.printf("other\n"); }
    }
    var q: E = mk(3);
    match q {
        E.Pt(p) => { io.printf("pt %d %d\n", p.a, p.b); }
        _ => { io.printf("other\n"); }
    }
    return 0;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy "$TMP/vp.craft" -o "$TMP/vp" \
    >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "craft build exits 0"
else
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
fi

if [ -x "$TMP/vp" ]; then
    rc=0
    sc_cmd 30 "$TMP/vp" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 0 ]; then
        pass "program exits 0"
    else
        bad "program exit $rc: $(tr '\n' ' ' <"$TMP/run.err")"
    fi
    want='num 2
text hi
pt 3 4'
    if [ "$(cat "$TMP/run.out")" = "$want" ]; then
        pass "stdout carries the payload values"
    else
        bad "stdout was [$(tr '\n' ' ' <"$TMP/run.out")]"
    fi
else
    bad "no executable at $TMP/vp"
fi

exit "$fail"
