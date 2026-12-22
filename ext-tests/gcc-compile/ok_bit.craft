// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bit.c
// tags: portable c89
// c-note: implicit-int K&R definitions become typed i32 functions
// c-note: returning 1/0 for the boolean result in bar.
fn bar(a: i32) -> i32 {
    if (a == 0) {
        return 1;
    }
    return 0;
}
fn foo(a: i32) -> i32 {
    if ((a & (1 << 26)) >= 0) {
        return 1;
    } else {
        return 2;
    }
}
