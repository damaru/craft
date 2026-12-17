// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr52286.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the #if on __SIZEOF_INT__ resolves to the int branch. The
// c-note: empty asm("" : "=r" (a) : "0" (0)) only sets a to 0 and is
// c-note: dropped. The bitwise expression is parenthesized per SafeC
// c-note: operator rules.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var a: i32 = 0;
    var b: i32 = 0;
    b = ((~a | 1) & -2038094497);
    if (b >= 0) {
        abort();
    }
    return 0;
}
