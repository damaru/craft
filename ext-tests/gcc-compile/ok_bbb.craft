// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bbb.c
// tags: portable c89
// c-note: the tentative definition struct looksets lkst[] becomes a
// c-note: [1]looksets var global. p-- in the comparison is sequenced
// c-note: (compare, then step the var pointer parameter) inside
// c-note: unsafe; the result is discarded as in C.
struct looksets {
    lset: [10]i32
}
var lkst: [1]looksets = [looksets { lset: [0, ..] }];
fn flset(var p: ptr looksets) -> void {
    var res: bool = false;
    unsafe {
        res = p > (&lkst[0]) as ptr looksets;
        p = p - 1;
    }
}
