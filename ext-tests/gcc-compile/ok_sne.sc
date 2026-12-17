// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/sne.c
// tags: portable c89
fn foo(a: f64) -> i32 {
    if (a != 0.0) {
        return 1;
    }
    return 0;
}