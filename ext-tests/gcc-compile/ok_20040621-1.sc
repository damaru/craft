// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040621-1.c
// tags: portable c89
// c-note: uninitialized locals zero-initialized.
fn ssbgst(c: i32, k: i32) -> i32 {
    var a: i32 = 0;
    var i: i32 = 0;
    var j: i32 = 0;
    a = 0;
    i = 1;
    j = k;
    while (j != 0) {
        a += (j + i) * (k + i + c) + (j + i + c);
        j = j - 1;
    }
    return a;
}
