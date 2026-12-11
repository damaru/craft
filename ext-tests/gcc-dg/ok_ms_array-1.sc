// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_array-1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=gnu99 -Wformat=2 (target mingw only);
// c-note: checks format checking of constant arrays (the MS twin
// c-note: of ok_array-1.sc): a1/c1/p1/q1 clean, a2/c2/p2/q2 with a
// c-note: long warn "format", b1/b2 unterminated, d/e warn "not a
// c-note: string literal". SafeC has no format checker, so every
// c-note: call is kept verbatim in force and type-checks as written.
// c-note: Spellings follow ok_array-1.sc exactly: const char a1[]/
// c-note: a2[]/c1[]/c2[] become item-level const str (static dropped,
// c-note: SafeC item level has no static), the unterminated b1[3]/
// c-note: b2[1] become var c_char arrays with the same bytes and no
// c-note: terminator (a const array literal would hit E601), non-
// c-note: const d becomes a var str, volatile e a var c_schar array
// c-note: (no volatile qualifier) passed via raw_ptr as ptr const
// c_char for C's (const char *) cast; locals p1/p2 and static
// c-note: copies q1/q2 are fn-local const str. Format values go
// c-note: through raw_ptr(s) as ptr const c_char.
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
fn main() -> i32 {
    return 0;
}
