// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20120727-2.c
// tags: portable c89 gcc-ext
// c-note: the dg -mfpmath=387 option is dropped (no SafeC spelling).
// c-note: The anonymous union gets the name u_union, and its char*
// c-note: member becomes ptr const c_char (the only assignment is a
// c-note: string literal). The double member read/write goes through
// c-note: a local inside unsafe. The "" assignment goes through a
// c-note: named str const and raw_ptr, since a literal does not
// c-note: coerce to a ptr const c_char field.
union u_union {
    p: ptr const c_char,
    d: f64
}
var u: u_union = u_union { p: null };
const empty_s: str = "";
fn f() -> void {
    unsafe {
        u.p = raw_ptr(empty_s) as ptr const c_char;
    }
    var dv: f64 = 0.0;
    unsafe {
        dv = u.d;
    }
    dv = dv + 1.1;
    unsafe {
        u.d = dv;
    }
}
