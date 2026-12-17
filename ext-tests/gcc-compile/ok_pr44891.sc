// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr44891.c
// tags: portable c89
// c-note: extern gi/gf data declarations are defined here as var
// c-note: globals (extern data has no SafeC form) and accessed inside
// c-note: unsafe. pf++/pf-- become pointer arithmetic in unsafe; the
// c-note: *(int*)pf read is a cast inside the same block.
struct S {
    f: f32,
    l: c_long
}
var gi: i32 = 0;
var gf: f32 = 0.0;
fn foo(p: c_long) -> c_long {
    var s: S = S { };
    var pf: ptr f32 = null;
    s.l = p;
    pf = (&s.f) as ptr f32;
    unsafe {
        pf = pf + 1;
        pf = pf - 1;
    }
    var three3: f32 = 3.3;
    unsafe {
        gf = *pf + three3;
        gi = (*(pf as ptr i32)) + 2;
    }
    return s.l + (6 as c_long);
}
