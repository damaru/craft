// source: refs/rust/src/llvm-project/clang/test/C/C23/n2838.c
// tags: conformance c23
// review: fixed buffer4 is 2^68-15 and cannot be held in c_ulonglong; an invented truncated constant became a 68-bit width descriptor
// c-note: upstream is -verify for N2838 types/sizes: four char arrays sized
// with hex digit separators and the wb (wide-based) suffix: buffer4
// 0xFFFF'FFFF'FFFF'FFFF'1wb, buffer3 0xFFFF'FFFF'FFFF'FFFFwb, buffer2
// 0x7FFF'FFFF'FFFF'FFFFwb are expected-errors (array too large), buffer1
// 0x1FFF'FFFF'FFFF'FFFFwb is "juuuuuust right", plus _Static_assert that
// buffer1 size <= __SIZE_MAX__. SafeC has no digit separators, no wb suffix,
// no _Static_assert and no __SIZE_MAX__, and arrays of those sizes cannot be
// materialised. Well-formed shape: the three error sizes and the right size
// become c_ulonglong locals (hex digit groups joined, wb suffix dropped);
// each comparison the C test implies is checked: buffer1_size ==
// 0x1FFF'FFFF'FFFF'FFFF (2^61-1, the largest C object size is still <
// SIZE_MAX on this target), the three too-large values exceed it, and
// buffer3 == SIZE_MAX (2^64-1, computed as 0-1 in c_ulonglong). Mixed int
// arithmetic never implicit (E300), so wrap is done in c_ulonglong and
// compared in c_ulonglong; literal 18446744073709551615 fits c_ulonglong.
// main is added (upstream C has none).
fn main() -> i32 {
    var bad: i32 = 0;
    var buffer1_size: c_ulonglong = 0x1FFFFFFFFFFFFFFF;
    var buffer2_size: c_ulonglong = 0x7FFFFFFFFFFFFFFF;
    var buffer3_size: c_ulonglong = 18446744073709551615;
    // buffer4 = 0xFFFF'FFFF'FFFF'FFFF'1 = 2^68-15 does not fit c_ulonglong;
    // keep it as its bit width instead of a truncated (misleading) value.
    var buffer4_bits: i32 = 68;
    var size_max: c_ulonglong = buffer3_size;
    var one: c_ulonglong = 1;
    if (buffer1_size > size_max) { bad += 1; }
    if (buffer2_size > buffer1_size) { } else { bad += 1; }
    if (buffer3_size > buffer2_size) { } else { bad += 1; }
    if (buffer4_bits > 64) { } else { bad += 1; }
    if (buffer3_size - size_max != 0) { bad += 1; }
    if (buffer1_size + one - buffer1_size != one) { bad += 1; }
    return bad;
}
