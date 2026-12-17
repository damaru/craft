// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/cmp.c
// tags: portable c89
// c-note: char/double/long become c_char/f64/c_long. sizeof of the
// c-note: union is usize, so extra is widened for the comparison and
// c-note: narrowed back on assignment.
struct fooalign {
    x: c_char,
    d: f64
}
union fooround {
    x: c_long,
    d: f64
}
fn foo() -> i32 {
    var extra: i32 = 4;
    if ((extra as usize) < sizeof(fooround)) {
        extra = sizeof(fooround) as i32;
    }
    return extra;
}
