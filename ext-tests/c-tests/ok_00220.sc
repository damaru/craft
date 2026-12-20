// source: refs/c-testsuite/tests/single-exec/00220.c
// tags: portable c99 needs-libc needs-cpp
// review: ok
// run: 0068 0065 006C 006C 006F 0024 0024 4F60 597D 00A2 00A2 4E16 754C 20AC 20AC 0077 006F 0072 006C 0064 
// c-note: wchar_t is the 32-bit code point type on this platform, so it
// becomes c_uint; the L"" literal becomes an explicit array of code points
// with .. zero-filling the terminating null; the pointer walk keeps C's
// for loop as a while over the pointer until the zero; %04X prints each
// code point as four hex digits and the trailing space is part of the
// format
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 { unsafe {
    var s: [21]c_uint = [0x68, 0x65, 0x6C, 0x6C, 0x6F, 0x24, 0x24, 0x4F60, 0x597D, 0xA2, 0xA2, 0x4E16, 0x754C, 0x20AC, 0x20AC, 0x77, 0x6F, 0x72, 0x6C, 0x64, ..];
    var p: ptr c_uint = raw_ptr(s);
    while (*p != 0) {
        var r1: c_int = printf("%04X ", (*p) as c_uint);
        p = p + 1;
    }
    var r2: c_int = printf("\n");
    return 0;
} }