// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/951220-1.c
// tags: portable c89
// c-note: char is c_char. The *x reads are in unsafe and the C logical
// c-note: result is returned as 1 or 0 through an if.
fn f(x: ptr c_char) -> i32 {
    var v: c_char = 0 as c_char;
    unsafe {
        v = *x;
    }
    var r: bool = ((v & (2 as c_char)) != (0 as c_char)) || ((v & (3 as c_char)) != (0 as c_char));
    if (r) {
        return 1;
    }
    return 0;
}
