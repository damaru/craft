// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/r.c
// tags: portable c89
fn r(a: i32, b: i32) -> i32 {
    if (a < b) {
        return 1;
    } else {
        return 2;
    }
}
