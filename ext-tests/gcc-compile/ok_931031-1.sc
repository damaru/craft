// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/931031-1.c
// tags: portable c89
// c-note: the 1-bit fields pad/no are widened to plain c_uint fields;
// c-note: the b->no read is inside unsafe and the && is over bools,
// c-note: with the result cast back to c_char.
struct s {
    pad: c_uint,
    no: c_uint
}
fn f(b: ptr s, c: i32) -> void {
    var d: c_char = 0;
    var bv: c_uint = 0;
    unsafe {
        bv = (*b).no;
    }
    var cond: bool = (bv != (0 as c_uint)) && (c != 0);
    d = (cond as i32) as c_char;
}
