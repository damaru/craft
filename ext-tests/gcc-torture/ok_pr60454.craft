// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr60454.c
// tags: portable c99 needs-libc gcc-ext needs-cpp
// c-note: uint32_t becomes c_uint and the __fake_const_swab32
// c-note: macro becomes a plain fn with the same expression
// c-note: (note it is not a true byte swap). Masks above 65535
// c-note: are composed from 16-bit chunks (E313 in c_uint
// c-note: literal context); the UL suffixes are dropped. The
// c-note: noinline/noclone attribute is dropped and
// c-note: __builtin_abort is abort. sizeof keeps its type form.
extern "C" {
    fn abort() -> void;
}
fn fake_swap32(v: c_uint) -> c_uint {
    var lo: c_uint = v & (255 as c_uint);
    var mid: c_uint = v & (65280 as c_uint);
    var hi: c_uint = v & (((255 as c_uint) << 16) as c_uint);
    var t1: c_uint = (lo << 24) as c_uint;
    var t2: c_uint = (mid << 8) as c_uint;
    var t3: c_uint = (lo << 8) as c_uint;
    var t4: c_uint = hi >> 24;
    return ((((t1 | t2) | t3) | mid) | t4);
}
fn main() -> i32 {
    if (sizeof(c_uint) * (8 as usize) != (32 as usize)) {
        return 0;
    }
    var inv: c_uint = (((4660 as c_uint) << 16) as c_uint) | (22136 as c_uint);
    var expv: c_uint = (((30806 as c_uint) << 16) as c_uint) | (32274 as c_uint);
    if (fake_swap32(inv) != expv) {
        abort();
    }
    return 0;
}
