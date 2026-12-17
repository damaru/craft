// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr42703.c
// tags: portable c89 gcc-ext
// c-note: __extension__ is dropped. The anonymous union gets the name
// c-note: dd_u; its byte array is widened from [4] to [8]c_uchar
// c-note: because the C code reads/writes dd.c[4] past the declared
// c-note: [4] (the test is compile-only). The comma expression is
// c-note: sequenced. Union accesses are inside unsafe.
type ScmUInt64 = c_ulonglong;
union dd_u {
    l: ScmUInt64,
    c: [8]c_uchar
}
fn swapb64(loc: ptr ScmUInt64) -> void {
    var dd: dd_u = dd_u { l: 0 };
    var t: c_uchar = 0;
    unsafe {
        dd.l = *loc;
        t = dd.c[3 as usize];
        dd.c[3 as usize] = dd.c[4 as usize];
        dd.c[4 as usize] = t;
    }
}
