// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr94179.c
// tags: portable c89
// c-note: the null-struct field offset ((struct S *)0)->d is
// c-note: the constant 1; the address of a.e[b != 0] minus 1 is
// c-note: formed inside unsafe and cast to unsigned char *.
// c-note: The struct tag S becomes S_s (tag/value namespace).
struct S_s {
    c: c_char,
    d: c_char,
    e: [64]c_char
}
var a: S_s = S_s { c: 0 as c_char, d: 0 as c_char, e: [0 as c_char, ..] };
fn foo(b: i32) -> ptr c_uchar {
    var idx: usize = 0;
    if (b != 0) {
        idx = 1;
    } else {
        idx = 0;
    }
    unsafe {
        return (((&a.e[idx]) as ptr c_char) - 1) as ptr c_uchar;
    }
}
