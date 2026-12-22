#!/bin/sh
# ISS-178: an index into a struct member array.
#
# `struct S { a: [4]i32 }`, `s.a[1]` checked clean and then stopped in
# lowering with "E600-slice: unsupported construct HK_INDEX_BI (node kind
# 261)".  The index renderer asks `sub` for the base's C text, and `sub` had
# no arm for a field access: `s.a` is HX_QUAL with a null def (or HX_MEMBER),
# and the HX_QUAL arm returned NULL as soon as the def was null.  Struct
# literals with array fields already lowered (ISS-190(a)); this is the read
# and write path through the member place.
#
# `sub` now delegates a def-less HX_QUAL and an HX_MEMBER to ex_struct, the
# member renderer, so `s.a[i]` lowers to `((l_s).a)[check]` and the assignment
# `s.a[2] = 9` lowers through the same place.  The fixture covers a field, a
# nested field, a field reached through an explicit raw-pointer dereference
# (`(*p).a[3]`, ISS-216: a raw pointer never auto-dereferences), and a write
# to a field element.  The C is compiled with gcc and clang under
# -Wpedantic -Werror and the program exits 21 = 2 + 6 + 4 + 9.
set -eu

. "$(dirname "$0")/../scripts/lib.sh"

CRAFT=$(sc_craft)
TMP=$(sc_scratch native_member_array_index)
sc_trap_rm "$TMP"
sc_need_craft

fail=0
pass() { printf 'PASS ok_member_array_index: %s\n' "$1"; }
bad() {
    printf 'FAIL ok_member_array_index: %s\n' "$1" >&2
    fail=1
}

cat >"$TMP/mem.craft" <<'SC'
struct In { a: [2]i32, k: i32 }
struct S { inner: In, a: [4]i32 }

fn main() -> i32 {
    var s: S = S { inner: In { a: [5, 6], k: 7 }, a: [1, 2, 3, 4] };
    var p: ptr S = (&s) as ptr S;
    var v: i32 = unsafe { (*p).a[3] };
    s.a[2] = 9;
    return s.a[1] + s.inner.a[1] + v + s.a[2];
}
SC

rc=0
sc_cmd "$SC_TIMEOUT" "$CRAFT" build --emit=legacy --keep-c --build-dir "$TMP/build" \
    "$TMP/mem.craft" -o "$TMP/mem" >"$TMP/build.out" 2>"$TMP/build.err" || rc=$?
if [ "$rc" -ne 0 ]; then
    bad "craft build exited $rc: $(tr '\n' ' ' <"$TMP/build.err")"
    exit 1
fi
pass "craft build exits 0"

C=$TMP/build/mem.c
if [ -f "$C" ]; then
    if grep -qF '((l_s).a)[sc_H5indexGP3i32E' "$C"; then
        pass "a field array is indexed through the member place"
    else
        bad "no member-array index in the emitted C"
        grep -n 'l_s' "$C" >&2 || true
    fi
    if grep -qF '((l_s).inner).a)[sc_H5indexGP3i32E' "$C"; then
        pass "a nested field array is indexed through both members"
    else
        bad "no nested member-array index in the emitted C"
        grep -n 'inner' "$C" >&2 || true
    fi
    if grep -qF '((*(l_p))).a)[sc_H5indexGP3i32E' "$C"; then
        pass "a field array of an explicit raw deref indexes through the member place"
    else
        bad "no pointer-member array index in the emitted C"
        grep -n 'l_p' "$C" >&2 || true
    fi
    if grep -qF '((l_s).a)[sc_H5indexGP3i32E(((int32_t)2), 4u, "", 0u, 0u)] = ((int32_t)9);' "$C"; then
        pass "a write to a field element lowers through the same place"
    else
        bad "the field-element write is missing"
        grep -n 'int32_t)9' "$C" >&2 || true
    fi
    if grep -qF 'E600-slice' "$C"; then
        bad "the emitted C still carries an E600-slice marker"
    else
        pass "the emitted C carries no E600-slice marker"
    fi
else
    bad "no generated C at $C"
fi

cc_list=
for cc in gcc clang; do
    if command -v "$cc" >/dev/null 2>&1; then
        cc_list="$cc_list $cc"
    fi
done
if [ -z "$cc_list" ]; then
    printf 'SKIP ok_member_array_index: no C compiler on PATH\n'
else
    for cc in $cc_list; do
        rc=0
        sc_cmd "$SC_TIMEOUT" "$cc" -std=c11 -Wall -Wextra -Wpedantic \
            -Wno-unknown-pragmas -Werror -I "$SC_ROOT/runtime" \
            -c "$C" -o "$TMP/mem.o" >"$TMP/cc.out" 2>"$TMP/cc.err" || rc=$?
        if [ "$rc" -eq 0 ]; then
            pass "$cc accepts the emitted C under -Wpedantic -Werror"
        else
            bad "$cc rejected the emitted C: $(tr '\n' ' ' <"$TMP/cc.err")"
        fi
    done
fi

if [ "$fail" -eq 0 ]; then
    rc=0
    sc_cmd 30 "$TMP/mem" >"$TMP/run.out" 2>"$TMP/run.err" || rc=$?
    if [ "$rc" -eq 21 ]; then
        pass "program exits 21 (reads and writes every member array)"
    else
        bad "program exit $rc, wanted 21 (stderr: $(tr '\n' ' ' <"$TMP/run.err"))"
    fi
fi

exit "$fail"
