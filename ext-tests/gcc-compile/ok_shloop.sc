// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/shloop.c
// tags: portable c89
// c-note: volatile on p is dropped.
fn main() -> i32 {
    var p: i32 = 0;
    for (var i: i32 = 10000000; i > 0; i -= 1) {
        p = i >> 10;
    }
    return 0;
}
