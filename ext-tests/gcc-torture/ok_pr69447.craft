// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr69447.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) dropped; the u8/u16/
// c-note: u32/u64 typedefs become the c_* types directly (aliases
// c-note: named after prelude types are rejected); parameters are
// c-note: declared var because the C body assigns to them.
extern "C" {
    fn abort() -> void;
}
fn foo(var u8_0: c_uchar, var u16_0: c_ushort, var u64_0: c_ulonglong, var u8_1: c_uchar, var u16_1: c_ushort, var u64_1: c_ulonglong, var u64_2: c_ulonglong, var u8_3: c_uchar, var u64_3: c_ulonglong) -> c_ulonglong {
    u64_1 = u64_1 * (0x7730 as c_ulonglong);
    u64_3 = u64_3 * u64_3;
    u16_1 = u16_1 | (u64_3 as c_ushort);
    u64_3 = u64_3 - (2 as c_ulonglong);
    u8_3 = (((u8_3 as c_ulonglong) / u64_2) as c_uchar);
    u8_0 = u8_0 | (3 as c_uchar);
    u64_3 = u64_3 % (u8_0 as c_ulonglong);
    u8_0 = u8_0 - (1 as c_uchar);
    return ((u8_0 as c_ulonglong) + (u16_0 as c_ulonglong) + u64_0 + (u8_1 as c_ulonglong) + (u16_1 as c_ulonglong) + u64_1 + (u8_3 as c_ulonglong) + u64_3);
}
fn main() -> i32 {
    var x: c_uint = (foo(1, 1, 1, 1, 1, 1, 1, 1, 1) as c_uint);
    if (x != (0x7737 as c_uint)) {
        abort();
    }
    return 0;
}
