// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/acc1.c
// tags: portable c89
// c-note: the dg -ffast-math option line is dropped (check mode);
// c-note: the tail recursion is translated as-is.
fn foo(n: i32, f: f64) -> f64 {
    if (n == 0) {
        return f;
    } else {
        return f + foo(n - 1, f);
    }
}
fn bar(n: i32, f: f64) -> f64 {
    if (n == 0) {
        return f;
    } else {
        return f * bar(n - 1, f);
    }
}
