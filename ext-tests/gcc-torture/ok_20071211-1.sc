// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20071211-1.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: <limits.h>-style __SIZEOF_INT__ >= 4 picks unsigned int for
// c-note: f2, so it becomes c_uint; SafeC structs have no C bit-fields,
// c-note: so f1 (40 bits) and f2 (24 bits) are plain fields and the
// c-note: 24-bit wraparound of ++f2 is emulated with an explicit mask
// c-note: (the test measures the wrap, not the layout); the empty asm
// c-note: volatile memory barrier is dropped; global accesses are
// c-note: inside unsafe.
struct Bitf {
    f1: c_ulonglong,
    f2: c_uint,
}
var sv: Bitf = Bitf { f1: 0 as c_ulonglong, f2: 0 as c_uint };
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var f2v: i32 = 0;
    unsafe {
        sv.f2 = ((1 as c_uint) << (24 as c_uint)) - (1 as c_uint);
        sv.f2 = (sv.f2 + (1 as c_uint)) & (0xffffff as c_uint);
        f2v = sv.f2 as i32;
        if (f2v != 0) {
            abort();
        }
    }
    return 0;
}
