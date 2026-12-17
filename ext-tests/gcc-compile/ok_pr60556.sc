// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr60556.c
// tags: portable c89
// c-note: casting a function value itself to an integer is not
// c-note: accepted, so the C (long)&g is taken address-first as
// c-note: ((&g) as ptr void) as c_ulong inside unsafe (the C
// c-note: long is c_ulong here). The g prototype becomes an
// c-note: extern "C" declaration.
extern "C" {
    fn g(x: i32) -> i32;
}
fn f() -> c_ulonglong {
    var v: c_ulong = 0;
    unsafe {
        v = ((&g) as ptr void) as c_ulong;
    }
    return v as c_ulonglong;
}
