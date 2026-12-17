// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/950512-1.c
// tags: portable c89
// c-note: uint16 is c_ushort (typedef dropped). The comma expression
// c-note: splits into the two stores through w (inside unsafe); each
// c-note: right-hand side keeps its two g(0) calls and is cast through
// c-note: c_ushort as in C before the c_uchar store.
extern "C" {
    fn g(x: i32) -> i32;
}
fn f(w: ptr c_uchar) -> void {
    var v2: c_ushort = (((((g(0) % 10000 + 42) & 0xFF) << 8) | (((g(0) % 10000 + 42) >> 8) & 0xFF)) & 0xFF) as c_ushort;
    unsafe {
        w[2] = v2 as c_uchar;
    }
    var v3: c_ushort = ((((g(0) % 10000 + 42) & 0xFF) << 8) | (((g(0) % 10000 + 42) >> 8) & 0xFF)) as c_ushort;
    unsafe {
        w[3] = (v3 >> 8) as c_uchar;
    }
}
