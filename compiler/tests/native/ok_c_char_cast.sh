#!/bin/sh
# LH-H2: a cast to a signed `c_char` emits the helper it calls.
#
# unsigned_kind() had no IK_C_CHAR arm, so it answered IK_COUNT; emit_narrow()
# then returned before writing the body while chelp_cast_int() still handed
# back the mangled name.  The emitted C therefore called a function that was
# never defined:
#
#     static inline char sc_H4castGP3i32P6c_charE(...);   /* never defined */
#     char l_c = sc_H4castGP3i32P6c_charE(l_x, "", 0u, 0u);
#
# which cc rejects ("implicit declaration of function") — a build failure, not
# a wrong value — so the case has to build and link.  `c_char` is the C `char`
# and not the language `char`, whose helper carries the Unicode check; the
# value check below therefore stays inside 0..127, where a signed and an
# unsigned c_char agree.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_c_char_cast)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_c_char_cast: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_c_char_cast: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/cc.craft" <<'EOF'
fn main() -> i32 {
    var x: i32 = 300;
    var c: c_char = x as c_char;          /* 300 mod 256 */
    var y: i64 = 812;
    var d: c_char = y as c_char;          /* 812 mod 256 */
    if (c as i32) != 44 {
        return 1;
    }
    if (d as i32) != 44 {
        return 2;
    }
    return 0;
}
EOF

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/cc.craft" -o "$TMP/cc" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -eq 0 ]; then
    pass "craft build exits 0"
else
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
fi

if [ -f "$TMP/build/cc.c" ]; then
    helper=$(sed -n 's/^static inline char \(sc_H[A-Za-z0-9_]*c_char[A-Za-z0-9_]*\)(.*/\1/p' \
        "$TMP/build/cc.c" | head -n 1)
    if [ -n "$helper" ]; then
        pass "the c_char cast helper has a definition ($helper)"
    else
        bad "no c_char cast helper definition in the emitted C"
    fi
else
    bad "no generated C at $TMP/build/cc.c"
fi

if [ -x "$TMP/cc" ]; then
    rc=0
    sc_cmd 30 "$TMP/cc" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 0 ]; then
        pass "program exits 0 (300 and 812 narrow to 44)"
    else
        bad "program exit $rc: $(tr '\n' ' ' <"$TMP/run.err")"
    fi
else
    bad "no executable at $TMP/cc"
fi

exit "$fail"
