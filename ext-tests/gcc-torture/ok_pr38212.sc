// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr38212.c
// tags: portable c89 needs-libc
// c-note: __restrict qualifiers and __attribute__((noinline)) are
// c-note: dropped; pointer arithmetic and dereference are in unsafe.
extern "C" {
    fn abort() -> void;
}
fn foo(p: ptr i32, i: i32) -> i32 {
    var pp: ptr i32 = p;
    var q: ptr i32 = null;
    var r: ptr i32 = null;
    var v: i32 = 0;
    var w: i32 = 0;
    unsafe {
        q = pp + 1;
        r = q - i;
        v = *r;
        *pp = 1;
        w = *r;
    }
    return v + w;
}
fn main() -> i32 {
    var i: i32 = 0;
    if (foo((&i) as ptr i32, 1) != 1) {
        abort();
    }
    return 0;
}
