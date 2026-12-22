// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr60072.c
// tags: portable c89 needs-libc gcc-ext
// c-note: *foo(&c) = 2 is sequenced through a local pointer
// c-note: copy in unsafe. The optimize(1) attribute is dropped.
// c-note: The var global c is accessed in unsafe.
extern "C" {
    fn abort() -> void;
}
var c: i32 = 1;
fn foo(p: ptr i32) -> ptr i32 {
    return p;
}
fn main() -> i32 {
    var rv: i32 = 0;
    unsafe {
        var fp: ptr i32 = foo((&c) as ptr i32);
        *fp = 2;
        rv = c - 2;
    }
    return rv;
}
