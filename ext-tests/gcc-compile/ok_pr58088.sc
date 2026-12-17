// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr58088.c
// tags: portable c89
fn bar(i: i32) -> i32 {
    return 1 | ((i * 2) & 254);
}
