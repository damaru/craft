// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/ifreg.c
// tags: portable c89
// c-note: union foo is renamed foo_u (a struct tag and the fn foo
// c-note: would collide in one namespace). The union field read is
// c-note: inside unsafe. The K&R-style definition has implicit int
// c-note: return in C; here it returns f32 (b.f + c).

union foo_u {
    f: f32,
    i: i32
}
fn foo(a: i32, c: f32) -> f32 {
    var b: foo_u = foo_u { i: 0 };
    b.i = a;
    var fv: f32 = 0.0;
    unsafe {
        fv = b.f;
    }
    return fv + c;
}
