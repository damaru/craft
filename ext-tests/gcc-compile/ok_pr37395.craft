// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37395.c
// tags: portable c89 gcc-ext
// c-note: the empty asm volatile("" : "=r"(i)) barrier is dropped
// c-note: and i is zero-initialised.
fn f(var j: i32) -> i32 {
    var i: i32 = 0;
    if (i >= 0) {
        j = 0;
    }
    return j;
}
