// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr49279.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the asm volatile in bar is dropped (it returns its input
// c-note: pointer unchanged); noinline/noclone are dropped;
// c-note: __restrict on p is dropped; field and element accesses
// c-note: go through local pointer copies inside unsafe.
struct S { a: i32, p: ptr i32 }
extern "C" {
    fn abort() -> void;
}
fn bar(p: ptr S) -> ptr S {
    return p;
}
fn foo(p: ptr i32, q: ptr i32) -> i32 {
    var s: S = S { a: 1, p: p };
    var r: i32 = 0;
    unsafe {
        var t: ptr S = bar((&s) as ptr S);
        (*t).p = q;
        var sp: ptr i32 = s.p;
        sp[0] = 0;
        var tp: ptr i32 = (*t).p;
        tp[0] = 1;
        r = sp[0];
    }
    return r;
}
fn main() -> i32 {
    var a: i32 = 0;
    var b: i32 = 0;
    if (foo((&a) as ptr i32, (&b) as ptr i32) != 1) {
        abort();
    }
    return 0;
}
