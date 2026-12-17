// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010711-2.c
// tags: portable c99
// c-note: typedef unsigned long long value uses c_ulonglong directly;
// c-note: the function named test is renamed testfn (reserved word); the
// c-note: post-decrement in the condition is sequenced via old.
fn foo(v: ptr c_ulonglong) -> void {
}
fn testfn() -> void {
    var v: c_ulonglong = 0;
    foo((&v) as ptr c_ulonglong);
    var old: c_ulonglong = v;
    v = v - (1 as c_ulonglong);
    if (old == (1 as c_ulonglong)) {
        foo((&v) as ptr c_ulonglong);
    }
}