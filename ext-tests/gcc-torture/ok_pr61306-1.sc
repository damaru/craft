// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr61306-1.c
// tags: portable c99 needs-libc gcc-ext needs-cpp
// c-note: int32_t/uint32_t become i32/c_uint and the
// c-note: __fake_const_swab32 macro becomes a plain fn with the
// c-note: same (sign-extending) expression. Masks above 65535
// c-note: are composed from 16-bit chunks; the top mask is built
// c-note: as the i32 shift (255 << 24) so the >> 24 sign-extends.
// c-note: The noinline/noclone attribute is dropped and
// c-note: __builtin_abort is abort. sizeof keeps its type form.
extern "C" {
    fn abort() -> void;
}
fn fake_bswap32(v: c_uint) -> c_uint {
    var lo: c_uint = v & (255 as c_uint);
    var mid: c_uint = v & (65280 as c_uint);
    var hi16: c_uint = v & (((255 as c_uint) << 16) as c_uint);
    var sx: i32 = v as i32;
    var topmask: i32 = (255 << 24);
    var top: i32 = (sx & topmask) >> 24;
    var t1: c_uint = (lo << 24) as c_uint;
    var t2: c_uint = (mid << 8) as c_uint;
    var t3: c_uint = hi16 >> 8;
    var t4: c_uint = top as c_uint;
    return (((t1 | t2) | t3) | t4);
}
fn main() -> i32 {
    if (sizeof(i32) * (8 as usize) != (32 as usize)) {
        return 0;
    }
    if (sizeof(c_uint) * (8 as usize) != (32 as usize)) {
        return 0;
    }
    var inv: c_uint = (((34661 as c_uint) << 16) as c_uint) | (17185 as c_uint);
    var expv: c_uint = (((65535 as c_uint) << 16) as c_uint) | (65415 as c_uint);
    if (fake_bswap32(inv) != expv) {
        abort();
    }
    return 0;
}
