// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr41282.c
// tags: portable c89
// c-note: bar is a declaration-only extern "C" fn. Union field write
// c-note: and read are sequenced inside unsafe.
struct S {
    iu: c_uint
}
union U {
    s: S,
    is: i32
}
extern "C" {
    fn bar() -> i32;
}
fn foo() -> S {
    var u: U = U { is: 0 };
    unsafe {
        u.is = bar();
    }
    unsafe {
        return u.s;
    }
    return S { iu: 0 };
}
