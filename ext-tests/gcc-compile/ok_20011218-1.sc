// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011218-1.c
// tags: portable c89
// c-note: field reads through x and the call through x->f are inside
// c-note: unsafe (fp is copied out, then called). Parameters are
// c-note: c_long/i32.
struct S_s {
    a: i32,
    b: i32,
    f: (c_long, i32) -> void
}
fn foo(x: ptr S_s) -> void {
    var c: c_long = 0;
    var fp: (c_long, i32) -> void = null;
    unsafe {
        c = ((*x).a as c_long) * (50 as c_long);
        c = c / ((*x).b as c_long);
        c = c * ((*x).b as c_long);
        fp = (*x).f;
    }
    fp(c, 0);
}
