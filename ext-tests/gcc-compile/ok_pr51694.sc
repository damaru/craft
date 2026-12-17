// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr51694.c
// tags: portable c89 gcc-ext
// c-note: K&R definition concretised: the function-pointer
// c-note: parameter (parameter named fn, renamed fnp) is spelled
// c-note: (ptr void, i32) -> void because the call passes (x, 0);
// c-note: the call is through the function-type parameter fnp.
// c-note: the implicitly declared baz becomes
// c-note: extern "C" baz(ptr void, ptr void) -> i32; bar calls
// c-note: foo(x) with the function argument missing in C,
// c-note: concretised to the stub function.
extern "C" {
    fn baz(a: ptr void, b: ptr void) -> i32;
}
fn stub(p: ptr void, n: i32) -> void { }
fn foo(x: ptr void, fnp: (ptr void, i32) -> void) -> void {
    var np: ptr void = null;
    var a: i32 = baz(np, x);
    fnp(x, 0);
}
fn bar() -> void {
    var x: ptr void = null;
    foo(x, stub);
}
