// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr45695.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the empty asm volatile ("" : "+r" (x)) in g is dropped (g
// c-note: is a no-op); the asm ("" : "=r" (l) : "0" (0)) in main is
// c-note: l = 0; noinline attributes are dropped; b is a local copy
// c-note: because f assigns to its parameter.
extern "C" {
    fn abort() -> void;
}
fn g(x: i32) -> void {
}
fn f(a: i32, b: i32, d: i32) -> i32 {
    var r: i32 = -1;
    var bb: i32 = b + d;
    if (d == a) {
        r = bb - d;
    }
    g(bb);
    return r;
}
fn main() -> i32 {
    var l: i32 = 0;
    if (f(l + 0, l + 1, l + 4) != -1) {
        abort();
    }
    if (f(l + 4, l + 1, l + 4) != 1) {
        abort();
    }
    return 0;
}
