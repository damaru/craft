// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930109-2.c
// tags: portable c89
// c-note: r is a var parameter because the body adds to it.
fn f(var r: i32) -> i32 {
    for (var i: i32 = 0; i < 2; i += 1) {
        r = r + (4 >> (i * 2));
        r = r + (2 >> (i * 2));
        r = r + (1 >> (i * 2));
    }
    return r;
}
