// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20060102-1.c
// tags: portable c89 needs-libc
// c-note: volatile on one is dropped; sizeof(x) * __CHAR_BIT__ - 1 folds to
// c-note: the literal 31 for i32; the ternary becomes an if expression;
// c-note: reads of the global one are inside unsafe.
var one: i32 = 1;
extern "C" {
    fn abort() -> void;
}
fn f(x: i32) -> i32 {
    var r: i32 = if ((x >> 31) != 0) { -1 } else { 1 };
    return r;
}
fn main() -> i32 {
    unsafe {
        var pos1: i32 = one;
        var neg1: i32 = -one;
        if (f(pos1) == f(neg1)) {
            abort();
        }
    }
    return 0;
}
