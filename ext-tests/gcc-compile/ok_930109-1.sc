// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930109-1.c
// tags: portable c89
// c-note: the function-static locals become file-scope vars
// c-note: (zero-initialized once, read inside unsafe); the K&R
// c-note: unsigned parameters become c_uint.
var c_f: c_short = 0;
var c_g: c_char = 0;
fn f(x: c_uint) -> c_uint {
    var cv: i32 = 0;
    unsafe {
        cv = c_f as i32;
    }
    return x >> cv;
}
fn g(x: c_uint) -> c_uint {
    var cv: i32 = 0;
    unsafe {
        cv = c_g as i32;
    }
    return x >> cv;
}
