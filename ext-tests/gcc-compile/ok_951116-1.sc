// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/951116-1.c
// tags: portable c89 gcc-ext
// c-note: the GNU nested function inner is lifted to item level taking
// c-note: the captured j and i as parameters (SafeC has no nested
// c-note: functions); it is never called in C. Uninitialised locals are
// c-note: zero here. k = i = j is sequenced explicitly.
fn inner_fn(j: i32, i: c_longlong) -> i32 {
    return (i + (j as c_longlong)) as i32;
}
fn f() -> i32 {
    var i: c_longlong = 0;
    var j: i32 = 0;
    var k: c_longlong = 0;
    i = j as c_longlong;
    k = i;
    return k as i32;
}
