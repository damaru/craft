// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/m68.c
// tags: portable c89
// c-note: the 0xffff0000 | 12345 mask is built in c_uint because the literal
// c-note: is above i32 max (E313); bar's result is cast back to i32.
fn foo(a: i32) -> i32 {
    return a | 12345;
}
fn bar(a: i32) -> i32 {
    var m: c_uint = ((65535 as c_uint) << (16 as c_uint)) | (12345 as c_uint);
    return ((a as c_uint) & m) as i32;
}
fn foobar(a: i32) -> i32 {
    return a - 128;
}
