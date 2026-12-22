// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr79089.c
// tags: portable c89 gcc-ext
// c-note: The GNU statement expression ({ d++; a.c = (struct S) {}; })
// c-note: is sequenced into plain statements: increment d, assign the
// c-note: zero struct to a.c, then assign a.c to e. All globals are
// c-note: accessed inside unsafe.
struct S {
    b: i32
}
struct T {
    c: S
}
var a: T = T {};
var d: i32 = 0;
var e: S = S {};
fn foo() -> void {
    unsafe {
        d = (d + 1);
        a.c = S { b: 0 };
        e = a.c;
    }
}
