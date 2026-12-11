// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/array-1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile with -std=gnu99 -Wformat=2; the test checks
// c-note: format checking of constant arrays: well-formed const
// c-note: arrays (a1 "foo", a2 "foo%d", c1/c2 static const, p1/p2
// c-note: locals, q1/q2 static locals) are checked clean, wrong-type
// c-note: uses (a2/c2/p2/q2 with a long) warn "format", unterminated
// c-note: arrays (b1[3] "foo" with no room for the NUL, b2[1] "1")
// c-note: warn "unterminated", and non-const/volatile arrays (d,
// c-note: (const char *)e) warn "not a string literal". SafeC has
// c-note: no preprocessor and no format checker, so
// c-note: #include "format.h" is resolved by hand (only printf is
// c-note: used) and every printf call is kept verbatim in force:
// c-note: const char a1[]/a2[] become item-level const str values,
// c-note: static is dropped (SafeC item level has no static), the
// c-note: unterminated b1/b2 become var byte arrays holding the
// c-note: same bytes with no terminator (a const array literal
// c-note: would hit E601 HX_ARRAY, the compile-time gap noted for
// c-note: ok_20000209-2.sc, so var is used), non-const d becomes a
// c-note: var str, volatile e becomes a var c_schar array (SafeC
// c-note: has no volatile qualifier) passed via raw_ptr as
// c-note: ptr const c_char as the C cast spells it, locals p1/p2
// c-note: are never-reassigned const str and their static copies
// c-note: q1/q2 are fn-local const str, and the long argument in
// c-note: the wrong-type calls keeps c_long so the call shape is
// c-note: unchanged. SafeC does not validate format strings
// c-note: against variadic arguments, so all calls type-check as
// c-note: written. foo becomes a SafeC fn (no main in C, none
// c-note: added); the format literals go through str vars and
// c-note: raw_ptr(s) as ptr const c_char as in ok_c90-printf-3.sc.
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
const a1: str = "foo";
const a2: str = "foo%d";
var b1: [3]c_char = [102, 111, 111];
var b2: [1]c_char = [49];
const c1: str = "foo";
const c2: str = "foo%d";
var d: str = "foo";
var e: [4]c_schar = [102, 111, 111, ..];
fn foo(i: i32, l: c_long) -> void {
    const p1: str = "bar";
    const p2: str = "bar%d";
    const q1: str = "bar";
    const q2: str = "bar%d";
    var r1: c_int = printf(raw_ptr(a1) as ptr const c_char);
    var r2: c_int = printf(raw_ptr(a2) as ptr const c_char, i);
    var r3: c_int = printf(raw_ptr(a2) as ptr const c_char, l);
    var r4: c_int = printf(raw_ptr(b1) as ptr const c_char);
    var r5: c_int = printf(raw_ptr(b2) as ptr const c_char);
    var r6: c_int = printf(raw_ptr(c1) as ptr const c_char);
    var r7: c_int = printf(raw_ptr(c2) as ptr const c_char, i);
    var r8: c_int = printf(raw_ptr(c2) as ptr const c_char, l);
    var r9: c_int = printf(raw_ptr(p1) as ptr const c_char);
    var r10: c_int = printf(raw_ptr(p2) as ptr const c_char, i);
    var r11: c_int = printf(raw_ptr(p2) as ptr const c_char, l);
    var r12: c_int = printf(raw_ptr(q1) as ptr const c_char);
    var r13: c_int = printf(raw_ptr(q2) as ptr const c_char, i);
    var r14: c_int = printf(raw_ptr(q2) as ptr const c_char, l);
    var r15: c_int = printf(raw_ptr(d) as ptr const c_char);
    var r16: c_int = printf(raw_ptr(e) as ptr const c_char);
    return;
}
