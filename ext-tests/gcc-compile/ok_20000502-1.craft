// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000502-1.c
// tags: portable c89
// c-note: static is dropped; minimum's parameters a/b are renamed
// c-note: av/bv (they shadowed the globals a/b in C). Global reads and
// c-note: the a = minimum(a, b) store are inside unsafe.
var a: i32 = 0;
var b: i32 = 0;
fn minimum(av: i32, bv: i32) -> i32 {
    if (av < bv) {
        return av;
    }
    return bv;
}
fn foo() -> i32 {
    var av: i32 = 0;
    var bv: i32 = 0;
    unsafe {
        av = a;
        bv = b;
        a = minimum(av, bv);
    }
    return 0;
}
fn bar() -> i32 {
    return foo();
}
