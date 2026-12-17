// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/addcc.c
// tags: portable c89
// c-note: K&R definition normalized; a/b are var parameters because
// c-note: the body assigns them. Index reads are inside unsafe. The
// c-note: ternary becomes an if/else temp return.
fn foo(p: ptr i32, var a: i32, var b: i32) -> i32 {
    unsafe {
        a += p[0];
        b += p[1];
    }
    if (a == 0) {
        return b;
    }
    return a;
}
fn bar(a: i32) -> i32 {
    if ((-a) > 0) {
        return 1;
    } else {
        return 2;
    }
}
