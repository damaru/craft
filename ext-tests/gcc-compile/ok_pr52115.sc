// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr52115.c
// tags: portable c89
// c-note: the extern int gi / float gf declarations become defined
// c-note: file-scope var globals (extern data is rejected, TI-43).
// c-note: pf stepping and the short cast of pf are inside unsafe.
struct S {
    f: f32,
    l: c_long
}
var gi: i32 = 0;
var gf: f32 = 0.0;
fn foo(p: c_long) -> c_long {
    var s: S = S { f: 0.0, l: 0 };
    var pf: ptr f32 = null;
    s.l = p;
    pf = (&s.f) as ptr f32;
    unsafe {
        pf = pf + 1;
        pf = pf - 1;
        gf = *pf + 3.3;
        gi = (*(pf as ptr c_short) as i32) + 2;
    }
    return s.l + (6 as c_long);
}
