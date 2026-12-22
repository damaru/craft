// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr91919.c
// tags: portable c89
// c-note: the ULL constants are composed from smaller literals
// c-note: (3355443200 exceeds the i32 literal range, E313) and
// c-note: shift counts are written in the c_ulonglong type.
fn foo(x: c_uint, y: i32) -> c_uint {
    var xv: c_ulonglong = x as c_ulonglong;
    var m1: c_ulonglong = (33554432 as c_ulonglong) * (100 as c_ulonglong);
    var yv: c_ulonglong = y as c_ulonglong;
    var m2: c_ulonglong = 1801439851 as c_ulonglong;
    var r: c_ulonglong = (xv * m1) + (((yv * m2) >> (29 as c_ulonglong)) >> (25 as c_ulonglong));
    return r as c_uint;
}
