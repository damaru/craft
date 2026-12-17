// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20121010-1.c
// tags: portable c89
// c-note: _IO_getc is an extern "C" declaration. Its i32 results are
// c-note: cast to c_uchar on assignment, and the byte assembly is
// c-note: sequenced in i32.
extern "C" {
    fn _IO_getc(fp: ptr i32) -> i32;
}
fn read_long(fp: ptr i32) -> i32 {
    var b0: c_uchar = _IO_getc(fp) as c_uchar;
    var b1: c_uchar = _IO_getc(fp) as c_uchar;
    var b2: c_uchar = _IO_getc(fp) as c_uchar;
    var b3: c_uchar = _IO_getc(fp) as c_uchar;
    var v: i32 = (b3 as i32) << 8;
    v = (v | (b2 as i32)) << 8;
    v = (v | (b1 as i32)) << 8;
    v = v | (b0 as i32);
    return v;
}
