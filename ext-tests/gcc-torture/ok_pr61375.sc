// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr61375.c
// tags: portable c99 needs-cpp gcc-ext
// c-note: the __UINT64_TYPE__/#ifdef typedef branches are resolved to
// c-note: c_ulonglong; there is no __int128 type, so the 128-bit input
// c-note: is concretised as a (hi, lo) pair of c_ulonglong halves and
// c-note: the mask 0xffff << 56 is applied across the pair; the
// c-note: sizeof/__CHAR_BIT__ guards and the noinline/noclone
// c-note: attribute are dropped (8-bit chars, 128-bit __int128 input
// c-note: 1 << 64 becomes hi = 1, lo = 0, giving central bits 0x100).
extern "C" {
    fn abort() -> void;
}
fn central_bits(hi: c_ulonglong, lo: c_ulonglong, in2: c_ulonglong) -> c_ulonglong {
    var cent: c_ulonglong = ((lo >> (56 as c_ulonglong)) | (hi << (8 as c_ulonglong))) & (65535 as c_ulonglong);
    return cent | in2;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    if (central_bits(1 as c_ulonglong, 0 as c_ulonglong, 2 as c_ulonglong) != (258 as c_ulonglong)) {
        abort();
    }
    return 0;
}
