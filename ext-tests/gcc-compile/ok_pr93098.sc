// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr93098.c
// tags: portable c89
// c-note: the hex masks are composed from 16-bit chunks
// c-note: (literals above i32 max are rejected, E313). The
// c-note: negative shift counts in the C source are written as
// c-note: wrapping c_ulonglong amounts (0 - k); SafeC requires
// c-note: the shift count to have the left operand type.
fn foo(var x: c_ulonglong) -> i32 {
    var m1: c_ulonglong = 21845 as c_ulonglong;
    m1 = (m1 * (65536 as c_ulonglong)) + (21845 as c_ulonglong);
    m1 = (m1 * (65536 as c_ulonglong)) + (21845 as c_ulonglong);
    m1 = (m1 * (65536 as c_ulonglong)) + (21845 as c_ulonglong);
    var m2: c_ulonglong = 13107 as c_ulonglong;
    m2 = (m2 * (65536 as c_ulonglong)) + (13107 as c_ulonglong);
    m2 = (m2 * (65536 as c_ulonglong)) + (13107 as c_ulonglong);
    m2 = (m2 * (65536 as c_ulonglong)) + (13107 as c_ulonglong);
    var m3: c_ulonglong = 3855 as c_ulonglong;
    m3 = (m3 * (65536 as c_ulonglong)) + (3855 as c_ulonglong);
    m3 = (m3 * (65536 as c_ulonglong)) + (3855 as c_ulonglong);
    m3 = (m3 * (65536 as c_ulonglong)) + (3855 as c_ulonglong);
    var m4: c_ulonglong = 257 as c_ulonglong;
    m4 = (m4 * (65536 as c_ulonglong)) + (257 as c_ulonglong);
    m4 = (m4 * (65536 as c_ulonglong)) + (257 as c_ulonglong);
    m4 = (m4 * (65536 as c_ulonglong)) + (257 as c_ulonglong);
    x = x - ((x >> ((0 as c_ulonglong) - (1 as c_ulonglong))) & m1);
    x = (x & m2) + ((x >> (2 as c_ulonglong)) & m2);
    x = (x + (x >> (4 as c_ulonglong))) & m3;
    return ((x * m4) >> (56 as c_ulonglong)) as i32;
}
fn bar(var x: c_ulonglong) -> i32 {
    var m1: c_ulonglong = 21845 as c_ulonglong;
    m1 = (m1 * (65536 as c_ulonglong)) + (21845 as c_ulonglong);
    m1 = (m1 * (65536 as c_ulonglong)) + (21845 as c_ulonglong);
    m1 = (m1 * (65536 as c_ulonglong)) + (21845 as c_ulonglong);
    var m2: c_ulonglong = 13107 as c_ulonglong;
    m2 = (m2 * (65536 as c_ulonglong)) + (13107 as c_ulonglong);
    m2 = (m2 * (65536 as c_ulonglong)) + (13107 as c_ulonglong);
    m2 = (m2 * (65536 as c_ulonglong)) + (13107 as c_ulonglong);
    var m3: c_ulonglong = 3855 as c_ulonglong;
    m3 = (m3 * (65536 as c_ulonglong)) + (3855 as c_ulonglong);
    m3 = (m3 * (65536 as c_ulonglong)) + (3855 as c_ulonglong);
    m3 = (m3 * (65536 as c_ulonglong)) + (3855 as c_ulonglong);
    var m4: c_ulonglong = 257 as c_ulonglong;
    m4 = (m4 * (65536 as c_ulonglong)) + (257 as c_ulonglong);
    m4 = (m4 * (65536 as c_ulonglong)) + (257 as c_ulonglong);
    m4 = (m4 * (65536 as c_ulonglong)) + (257 as c_ulonglong);
    x = x - ((x >> (1 as c_ulonglong)) & m1);
    x = (x & m2) + ((x >> ((0 as c_ulonglong) - (2 as c_ulonglong))) & m2);
    x = (x + (x >> (4 as c_ulonglong))) & m3;
    return ((x * m4) >> (56 as c_ulonglong)) as i32;
}
fn baz(var x: c_ulonglong) -> i32 {
    var m1: c_ulonglong = 21845 as c_ulonglong;
    m1 = (m1 * (65536 as c_ulonglong)) + (21845 as c_ulonglong);
    m1 = (m1 * (65536 as c_ulonglong)) + (21845 as c_ulonglong);
    m1 = (m1 * (65536 as c_ulonglong)) + (21845 as c_ulonglong);
    var m2: c_ulonglong = 13107 as c_ulonglong;
    m2 = (m2 * (65536 as c_ulonglong)) + (13107 as c_ulonglong);
    m2 = (m2 * (65536 as c_ulonglong)) + (13107 as c_ulonglong);
    m2 = (m2 * (65536 as c_ulonglong)) + (13107 as c_ulonglong);
    var m3: c_ulonglong = 3855 as c_ulonglong;
    m3 = (m3 * (65536 as c_ulonglong)) + (3855 as c_ulonglong);
    m3 = (m3 * (65536 as c_ulonglong)) + (3855 as c_ulonglong);
    m3 = (m3 * (65536 as c_ulonglong)) + (3855 as c_ulonglong);
    var m4: c_ulonglong = 257 as c_ulonglong;
    m4 = (m4 * (65536 as c_ulonglong)) + (257 as c_ulonglong);
    m4 = (m4 * (65536 as c_ulonglong)) + (257 as c_ulonglong);
    m4 = (m4 * (65536 as c_ulonglong)) + (257 as c_ulonglong);
    x = x - ((x >> (1 as c_ulonglong)) & m1);
    x = (x & m2) + ((x >> (2 as c_ulonglong)) & m2);
    x = (x + (x >> ((0 as c_ulonglong) - (4 as c_ulonglong)))) & m3;
    return ((x * m4) >> (56 as c_ulonglong)) as i32;
}
fn qux(var x: c_ulonglong) -> i32 {
    var m1: c_ulonglong = 21845 as c_ulonglong;
    m1 = (m1 * (65536 as c_ulonglong)) + (21845 as c_ulonglong);
    m1 = (m1 * (65536 as c_ulonglong)) + (21845 as c_ulonglong);
    m1 = (m1 * (65536 as c_ulonglong)) + (21845 as c_ulonglong);
    var m2: c_ulonglong = 13107 as c_ulonglong;
    m2 = (m2 * (65536 as c_ulonglong)) + (13107 as c_ulonglong);
    m2 = (m2 * (65536 as c_ulonglong)) + (13107 as c_ulonglong);
    m2 = (m2 * (65536 as c_ulonglong)) + (13107 as c_ulonglong);
    var m3: c_ulonglong = 3855 as c_ulonglong;
    m3 = (m3 * (65536 as c_ulonglong)) + (3855 as c_ulonglong);
    m3 = (m3 * (65536 as c_ulonglong)) + (3855 as c_ulonglong);
    m3 = (m3 * (65536 as c_ulonglong)) + (3855 as c_ulonglong);
    var m4: c_ulonglong = 257 as c_ulonglong;
    m4 = (m4 * (65536 as c_ulonglong)) + (257 as c_ulonglong);
    m4 = (m4 * (65536 as c_ulonglong)) + (257 as c_ulonglong);
    m4 = (m4 * (65536 as c_ulonglong)) + (257 as c_ulonglong);
    x = x - ((x >> (1 as c_ulonglong)) & m1);
    x = (x & m2) + ((x >> (2 as c_ulonglong)) & m2);
    x = (x + (x >> (4 as c_ulonglong))) & m3;
    return ((x * m4) >> ((0 as c_ulonglong) - (56 as c_ulonglong))) as i32;
}
