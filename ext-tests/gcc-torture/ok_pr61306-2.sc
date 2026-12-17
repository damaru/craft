// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr61306-2.c
// tags: portable c99 needs-libc gcc-ext needs-cpp
// c-note: int16_t/uint32_t become c_short/c_uint and the
// c-note: __fake_const_swab32 macro becomes a plain fn with the
// c-note: same expression (including the (int16_t) truncation
// c-note: and sign-extension in the second term, done through
// c_short/i32 conversions). Masks above 65535 are composed
// c-note: from 16-bit chunks. The noinline/noclone attribute is
// c-note: dropped and __builtin_abort is abort. sizeof keeps
// c-note: its type form.
extern "C" {
    fn abort() -> void;
}
fn fake_bswap32(v: c_uint) -> c_uint {
    var lo: c_uint = v & (255 as c_uint);
    var s16v: c_uint = ((v as c_short) as i32) as c_uint;
    var midmask: c_uint = (((255 as c_uint) << 16) as c_uint) | (65280 as c_uint);
    var mid: c_uint = (s16v & midmask) << 8;
    var hi16: c_uint = v & (((255 as c_uint) << 16) as c_uint);
    var himask: c_uint = ((255 as c_uint) << 24) as c_uint;
    var hi: c_uint = (v & himask) >> 24;
    var t1: c_uint = (lo << 24) as c_uint;
    var t3: c_uint = hi16 >> 8;
    return ((((t1 | mid) | t3) | hi) as c_uint);
}
fn main() -> i32 {
    if (sizeof(c_uint) * (8 as usize) != (32 as usize)) {
        return 0;
    }
    if (sizeof(c_short) * (8 as usize) != (16 as usize)) {
        return 0;
    }
    var inv: c_uint = (((33154 as c_uint) << 16) as c_uint) | (33668 as c_uint);
    var expv: c_uint = (((65411 as c_uint) << 16) as c_uint) | (33409 as c_uint);
    if (fake_bswap32(inv) != expv) {
        abort();
    }
    return 0;
}
