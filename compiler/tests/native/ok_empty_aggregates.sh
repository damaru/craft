#!/bin/sh
# Zero-sized aggregates are legal — spec/language.md §4.3, §4.3a and Q68.
#
# The review asked for a diagnostic on `struct S {}` and `[0]T`; the spec is
# explicit instead: both are legal, and both lower to the layout of a single
# `uint8_t` (size 1, alignment 1, the byte is padding).  C99 has neither an
# empty struct nor a zero-length array, so the emitter must spell that byte:
#
#     typedef struct S { uint8_t _dummy; } S;
#     uint8_t a[1];            /* for [0]T */
#
# What it emitted before was `typedef struct S { } S;` and `int32_t a[0];`.
# The empty struct made the generated C fail its own assertion
# (`sc_layout_chk_0[(sizeof(S) == 1)]` — gcc gives an empty struct size 0),
# and `T a[0]` was a GNU extension with size 0.  So "craft build exits 0" *is*
# the layout assertion here: every size, alignment and offset in this program
# is checked by the C compiler.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_empty_aggregates)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_empty_aggregates: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_empty_aggregates: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/ea.craft" <<'EOF'
struct Empty { }
struct Holder { e: Empty, a: [0]i32, n: i32 }

fn id(e: Empty) -> Empty { return e; }

fn main() -> i32 {
    var e: Empty = Empty { };
    var e2: Empty = id(e);
    var z: [0]i32;
    var h: Holder;
    h.n = 40;
    h.n = h.n + 2;
    return h.n;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/ea.craft" -o "$TMP/ea" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "craft build exits 0 and every layout assertion holds"
else
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
fi

if [ -f "$TMP/build/ea.c" ]; then
    if grep -q 'uint8_t _dummy;' "$TMP/build/ea.c"; then
        pass "the field-less struct has its one-byte member"
    else
        bad "no uint8_t _dummy member for the empty struct"
    fi
    if grep -q 'uint8_t [a-z_]*\[1\];' "$TMP/build/ea.c"; then
        pass "[0]T is declared as one uint8_t"
    else
        bad "no uint8_t[1] declaration for [0]T"
    fi
    if grep -q '\[0\];' "$TMP/build/ea.c"; then
        bad "emitted C still has a zero-length C array"
    else
        pass "no zero-length C array"
    fi
else
    bad "no generated C at $TMP/build/ea.c"
fi

if [ -x "$TMP/ea" ]; then
    rc=0
    sc_cmd 30 "$TMP/ea" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 42 ]; then
        pass "program exits 42"
    else
        bad "program exit $rc: $(tr '\n' ' ' <"$TMP/run.err")"
    fi
else
    bad "no executable at $TMP/ea"
fi

exit "$fail"
