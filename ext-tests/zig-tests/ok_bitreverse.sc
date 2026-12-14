// source: refs/zig/test/behavior/bitreverse.zig
// tags: portable zig
// c-note: @bitReverse modelled with shl/or loops over c_ulonglong; widths above 64 bits (u95/u96/u97/u128) have no SafeC counterpart and are dropped, vectors modelled elementwise
fn bitrev64(v: c_ulonglong, bits: c_uint) -> c_ulonglong {
    var r: c_ulonglong = 0;
    var i: c_uint = 0;
    while (i < bits) {
        r = (r << 1) | ((v >> i) & 1);
        i += 1;
    }
    return r;
}

fn main() -> i32 {
    var exp64: c_ulonglong = 0x8f7b3d591e6a2c48;
    if (bitrev64(0x123456789abcdef1, 64) != exp64) { return 1; }
    if (bitrev64(0x12345678, 32) != 0x1e6a2c48) { return 1; }
    if (bitrev64(0x1234, 16) != 0x2c48) { return 1; }
    if (bitrev64(0x12, 8) != 0x48) { return 1; }
    if (bitrev64(0x12, 5) != 0x9) { return 1; }
    if (bitrev64(0, 0) != 0) { return 1; }
    if (bitrev64(0x123456, 24) != 0x6a2c48) { return 1; }
    if (bitrev64(0x123456789a, 40) != 0x591e6a2c48) { return 1; }
    if (bitrev64(0x123456789abc, 48) != 0x3d591e6a2c48) { return 1; }
    if (bitrev64(0x123456789abcde, 56) != 0x7b3d591e6a2c48) { return 1; }
    return 0;
}
