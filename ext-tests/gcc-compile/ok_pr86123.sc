// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr86123.c
// tags: portable c99
// c-note: _Complex unsigned is represented as a struct pair (re, im)
// c-note: with componentwise equality; the complex division x / y is
// c-note: spelled out in c_ulonglong (numerator and denominator divided
// c-note: componentwise), so t1 != 0 tests either component.
struct CxU {
    re: c_uint,
    im: c_uint
}
fn foo(x: CxU, y: CxU) -> i32 {
    var den: c_ulonglong = ((y.re as c_ulonglong) * (y.re as c_ulonglong)) + ((y.im as c_ulonglong) * (y.im as c_ulonglong));
    var numre: c_ulonglong = ((x.re as c_ulonglong) * (y.re as c_ulonglong)) + ((x.im as c_ulonglong) * (y.im as c_ulonglong));
    var numim: c_ulonglong = ((x.im as c_ulonglong) * (y.re as c_ulonglong)) - ((x.re as c_ulonglong) * (y.im as c_ulonglong));
    var tre: c_ulonglong = numre / den;
    var tim: c_ulonglong = numim / den;
    var t2: i32 = 0;
    if ((tre != (0 as c_ulonglong)) || (tim != (0 as c_ulonglong))) {
        t2 = 1;
    }
    return t2;
}
fn bar(x: CxU, y: CxU) -> i32 {
    var den: c_ulonglong = ((y.re as c_ulonglong) * (y.re as c_ulonglong)) + ((y.im as c_ulonglong) * (y.im as c_ulonglong));
    var numre: c_ulonglong = ((x.re as c_ulonglong) * (y.re as c_ulonglong)) + ((x.im as c_ulonglong) * (y.im as c_ulonglong));
    var numim: c_ulonglong = ((x.im as c_ulonglong) * (y.re as c_ulonglong)) - ((x.re as c_ulonglong) * (y.im as c_ulonglong));
    var tre: c_ulonglong = numre / den;
    var tim: c_ulonglong = numim / den;
    var t2: i32 = 0;
    if ((tre == (0 as c_ulonglong)) && (tim == (0 as c_ulonglong))) {
        t2 = 1;
    }
    return t2;
}
