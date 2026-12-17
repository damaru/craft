// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010329-1.c
// tags: portable c89
// c-note: the global int a is read and the union field written inside
// c-note: unsafe; the local union is zero-initialised to a member.
union u {
    a: c_uchar,
    b: f64,
}
var a: i32 = 0;
fn foo() -> u {
    var b: u = u { a: 0 };
    unsafe {
        if (a != 0) {
            b.a = 1 as c_uchar;
        } else {
            b.a = 0 as c_uchar;
        }
        return b;
    }
}