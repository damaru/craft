// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040401-1.c
// tags: portable c89
// c-note: (unsigned char)((char)127 - bytes) sequenced through an i32
// c-note: temp with explicit casts. count is unused, as in C.
fn __atomic_readv_replacement(iov_len: c_uchar, count: i32, i: i32) -> i32 {
    var bytes: c_uchar = 0 as c_uchar;
    var v: i32 = 127 - (bytes as i32);
    if ((v as c_uchar) < iov_len) {
        return 22;
    }
    return 0;
}
