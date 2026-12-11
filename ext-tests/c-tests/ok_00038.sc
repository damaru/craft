// source: refs/c-testsuite/tests/single-exec/00038.c
// tags: portable c89
// review: ok
// c-note: sizeof(0)/sizeof(&x)/sizeof p become sizeof(i32)/sizeof(ptr i32);
// SafeC sizeof takes a type, not an expression
fn main() -> i32 {
    var x: i32 = 0;
    var p: ptr i32 = null;
    if (sizeof(i32) < 2) { return 1; }
    if (sizeof(i32) < 2) { return 1; }
    if (sizeof(c_char) < 1) { return 1; }
    if ((sizeof(i32) - 2) < 0) { return 1; }
    if (sizeof(ptr i32) != sizeof(ptr i32)) { return 1; }
    return 0;
}
