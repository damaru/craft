// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/386.c
// tags: portable c89 gcc-ext
// c-note: K&R definitions are normalised to typed parameters (the
// c-note: undeclared parameter a is i32). foobar is defined before
// c-note: main (no forward prototypes in SafeC). The uninitialised i
// c-note: in main becomes 0; foobar(i, &i) casts the pointer value to
// c-note: i32 inside unsafe. main falls off the end in C; return 0 added.
fn foobar(var a: i32, b: i32) -> i32 {
    var c: i32 = 0;
    c = a % b;
    a = a / b;
    return a + b;
}
fn foo(var a: i32, p: ptr i32) -> i32 {
    unsafe {
        p[0] = a;
    }
    a = (a as c_short) as i32;
    return a;
}
fn main() -> i32 {
    var i: i32 = 0;
    var pv: i32 = 0;
    unsafe {
        pv = ((&i) as ptr void) as i32;
    }
    foobar(i, pv);
    return 0;
}
