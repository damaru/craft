// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010903-1.c
// tags: portable c89 gcc-ext
// c-note: the empty-template asm volatile in foo is dropped (it only
// c-note: marks x->a read-modify-written); foo becomes an empty fn.
// static inline becomes plain fn. The global b is read inside unsafe.
struct A {
    a: c_long
}
fn foo(x: ptr A) -> void {
}
fn bar(x: ptr A) -> void {
    foo(x);
}
struct B {
    buf: [640]c_char,
    a: A
}
var b: [32]B = [B { buf: [0, ..], a: A { a: 0 } }, ..];
fn baz() -> i32 {
    var i: i32 = 1;
    while (i < 32) {
        var j: ptr B = null;
        unsafe {
            j = (&b[i as usize]) as ptr B;
            bar((&(*j).a) as ptr A);
        }
        i += 1;
    }
    return 0;
}
