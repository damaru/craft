// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000715-2.c
// tags: portable c89 needs-libc
// c-note: foo's ((unsigned char)(a + 1)) is a c_uchar cast (wrapping) and
// c-note: the product is done in c_uint after widening back; main's
// c-note: (unsigned char)~0 is (~(0 as c_uint)) cast to c_uchar then to
// c-note: c_uint for the parameter.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(a: c_uint) -> c_uint {
    var t: c_uchar = (a + (1 as c_uint)) as c_uchar;
    return (t as c_uint) * (4 as c_uint);
}
fn main() -> i32 {
    var a: c_uint = ((~(0 as c_uint)) as c_uchar) as c_uint;
    if (foo(a) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
