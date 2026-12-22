// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/BUG25.c
// tags: portable c89 gcc-ext
// c-note: implicit-int K&R definition becomes a typed i32 function.
// c-note: __builtin_ffs(a) (result discarded in C) is rewritten as
// c-note: the plain ffsv helper loop. A return 0 is added for the
// c-note: fall-off-the-end path.
fn ffsv(x: i32) -> i32 {
    for (var i: i32 = 0; i < 32; i += 1) {
        if (((x >> i) & 1) != 0) {
            return i + 1;
        }
    }
    return 0;
}
fn foo(a: i32) -> i32 {
    var r: i32 = ffsv(a);
    return 0;
}
