// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr93213.c
// tags: portable c99 needs-libc gcc-ext needs-cpp
// c-note: noipa/inline dropped; the __INT16/__INT32/__int128
// c-note: typedefs resolve to c_ushort/c_uint and a c_ulonglong
// c-note: holding only the low 64 bits of the u128 value (only its
// c-note: low byte is ever observed). __builtin_mul_overflow into
// c-note: c_uint is an explicit u64 product with overflow test
// c-note: against 2^32-1
// c-note: composed from u16 halves; the two __builtin_memmove byte
// c-note: copies into u16_1 become the equivalent low-byte updates.
// c-note: The memcpy calls in bar are plain array assignments and
// c-note: volatile on the char *p there is dropped.
extern "C" {
    fn abort() -> void;
}
fn foo(u16_1: c_ushort, u32_1: c_uint, u128_1: c_ulonglong) -> c_ushort {
    var lim: c_ulonglong = ((((0xffff as u64) << 16) | (0xffff as u64)) as c_ulonglong);
    var prod: c_ulonglong = (u32_1 as c_ulonglong) * (u16_1 as c_ulonglong);
    var ov: c_ulonglong = if (prod > lim) { 1 as c_ulonglong } else { 0 as c_ulonglong };
    var u128v: c_ulonglong = u128_1 - ov;
    var lo: c_ushort = 0 as c_ushort;
    var lobyte: c_ushort = (u128v & (255 as c_ulonglong)) as c_ushort;
    lo = ((lo & ((0xff00 as u32) as c_ushort)) | lobyte);
    return lo;
}
fn bar() -> void {
    var ba: [2]c_char = [1 as c_char, 2 as c_char];
    var bb: [2]c_char = [0, 0];
    var bc: [1]c_char = [2 as c_char];
    ba[0] = bb[0];
    ba[1] = bb[1];
    ba[0] = bc[0];
    if (ba[0] != (2 as c_char) || ba[1] != (0 as c_char)) {
        abort();
    }
}
fn main() -> i32 {
    var x: c_ushort = foo((0 - 1) as c_ushort, (0 - 1) as c_uint, 0 as c_ulonglong);
    if (x != (255 as c_ushort)) {
        abort();
    }
    bar();
    return 0;
}
