// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020323-1.c
// tags: portable c89
// c-note: bar is an extern "C" declaration. The (unsigned char *) &b
// c-note: and + sizeof (unsigned int) pointer formation are inside
// c-note: unsafe; a.a0/a.a1/a.a2 are then plain local struct fields.
struct A_s {
    a0: ptr c_uchar,
    a1: ptr c_uchar,
    a2: i32
}
extern "C" {
    fn bar(a: ptr A_s) -> void;
}
fn foo(x: i32) -> c_uint {
    var a: A_s = A_s {};
    var b: c_uint = 0;
    if (x < -128 || x > 255 || x == -1) {
        return 26;
    }
    unsafe {
        a.a0 = (&b) as ptr c_uchar;
        a.a1 = a.a0 + sizeof(c_uint);
    }
    a.a2 = 0;
    bar((&a) as ptr A_s);
    return b;
}
