// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr20621-1.c
// tags: portable c89
// c-note: the array-size condition sizeof(int) >= 4 && sizeof(void *) >= 4
// c-note: is true on the target, so the bound folds to the literal 16384
// c-note: (0x4000). The file-scope var gb is copied out inside unsafe
// c-note: before the by-value calls to foo.
struct Big { i: [16384]i32 }
var gb: Big = Big { i: [0, ..] };
fn foo(b: Big, x: i32) -> i32 {
    return b.i[x as usize];
}
fn main() -> i32 {
    var bl: Big = Big { i: [0, ..] };
    unsafe { bl = gb; }
    return foo(bl, 0) + foo(bl, 1);
}
