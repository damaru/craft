// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr81913.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__ dropped; the __UINT8_TYPE__/__UINT32_TYPE__
// c-note: typedefs are resolved directly to c_uchar/c_uint (aliases to
// c-note: prelude names are rejected); do-while becomes a structured
// c-note: while (true) with break; the -0x378704 and ~0xba64fc arguments
// c-note: are computed in i32 then cast; the expected value is composed
// c-note: in u32 from 16-bit chunks (E313).
extern "C" {
    fn abort() -> void;
}
fn b(var d: c_uchar, var e: c_uint, g: c_uint) -> c_uint {
    while (true) {
        e = e + g + (1 as c_uint);
        d = d - (1 as c_uchar);
        if (!(d >= (e as c_uchar))) {
            break;
        }
    }
    return e;
}
fn main() -> i32 {
    var a1: c_uint = ((0 - 3639044) as c_uint);
    var a2: c_uint = ((~0xba64fc) as c_uint);
    var x: c_uint = b(1 as c_uchar, a1, a2);
    var expv: u32 = ((55601 as u32) * (65536 as u32) + (37072 as u32));
    if ((x as u32) != expv) {
        abort();
    }
    return 0;
}
