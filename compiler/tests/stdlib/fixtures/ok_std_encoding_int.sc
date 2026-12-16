// q: Q93
// p14: fixed-width integer byte forms, get_*/put_*/bswap, offsets and the
// out-of-range rules (spec/lib/encoding.md §Fixed-width integers).
use enc = include(std/encoding.sc);

fn main() -> i32 {
    // to_le / to_be exact bytes.
    const a16: [2]u8 = enc.u16_to_le(0x1234);
    const b16: [2]u8 = enc.u16_to_be(0x1234);
    if a16[0] != 0x34 || a16[1] != 0x12 { return 1; }
    if b16[0] != 0x12 || b16[1] != 0x34 { return 2; }
    if enc.u16_from_le(a16) != 0x1234 { return 3; }
    if enc.u16_from_be(b16) != 0x1234 { return 4; }
    if enc.u16_from_le(b16) != 0x3412 { return 5; }
    if enc.u16_from_be(a16) != 0x3412 { return 6; }

    const a32: [4]u8 = enc.u32_to_le(0x12345678);
    const b32: [4]u8 = enc.u32_to_be(0x12345678);
    if a32[0] != 0x78 || a32[1] != 0x56 || a32[2] != 0x34 || a32[3] != 0x12 { return 7; }
    if b32[0] != 0x12 || b32[1] != 0x34 || b32[2] != 0x56 || b32[3] != 0x78 { return 8; }
    if enc.u32_from_le(a32) != 0x12345678 { return 9; }
    if enc.u32_from_be(b32) != 0x12345678 { return 10; }

    const v64: u64 = 0x0102030405060708;
    const a64: [8]u8 = enc.u64_to_le(v64);
    const b64: [8]u8 = enc.u64_to_be(v64);
    const expect_le: [8]u8 = [8, 7, 6, 5, 4, 3, 2, 1];
    const expect_be: [8]u8 = [1, 2, 3, 4, 5, 6, 7, 8];
    var i: usize = 0;
    while i < 8 {
        if a64[i] != expect_le[i] { return 11; }
        if b64[i] != expect_be[i] { return 12; }
        i = i + 1;
    }
    if enc.u64_from_le(a64) != v64 { return 13; }
    if enc.u64_from_be(b64) != v64 { return 14; }

    // put_* and get_* at a non-zero offset, aligned or not.
    var buf: [12]u8 = [0,0,0,0,0,0,0,0,0,0,0,0];
    match enc.put_u16_le(^buf[..], 1, 0xBEEF) { Ok() => { } Err(e) => { return 15; } }
    if buf[0] != 0 || buf[1] != 0xEF || buf[2] != 0xBE || buf[3] != 0 { return 16; }
    match enc.put_u16_be(^buf[..], 4, 0xBEEF) { Ok() => { } Err(e) => { return 17; } }
    if buf[4] != 0xBE || buf[5] != 0xEF || buf[6] != 0 { return 18; }
    match enc.put_u32_le(^buf[..], 6, 0xCAFEBABE) { Ok() => { } Err(e) => { return 19; } }
    if buf[6] != 0xBE || buf[7] != 0xBA || buf[8] != 0xFE || buf[9] != 0xCA { return 20; }
    match enc.put_u32_be(^buf[..], 0, 0xCAFEBABE) { Ok() => { } Err(e) => { return 21; } }
    if buf[0] != 0xCA || buf[1] != 0xFE || buf[2] != 0xBA || buf[3] != 0xBE { return 22; }

    // But buf[1..3] changed? put_u16_le at 1 wrote over 0xFE/0xBA. Rebuild.
    match enc.put_u32_be(^buf[..], 0, 0xCAFEBABE) { Ok() => { } Err(e) => { return 23; } }
    match enc.put_u16_le(^buf[..], 1, 0xBEEF) { Ok() => { } Err(e) => { return 24; } }
    match enc.get_u16_le(buf[..], 1) {
        Some(v) => { if v != 0xBEEF { return 25; } }
        None => { return 26; }
    }
    match enc.get_u16_be(buf[..], 1) {
        Some(v) => { if v != 0xEFBE { return 27; } }
        None => { return 28; }
    }
    match enc.get_u32_be(buf[..], 0) {
        Some(v) => { if v != 0xCAEF_BEBE { return 29; } }
        None => { return 30; }
    }
    match enc.put_u64_le(^buf[..], 0, 0x0102030405060708) { Ok() => { } Err(e) => { return 31; } }
    match enc.get_u64_le(buf[..], 0) {
        Some(v) => { if v != 0x0102030405060708 { return 32; } }
        None => { return 33; }
    }
    match enc.put_u64_be(^buf[..], 4, 0x0102030405060708) { Ok() => { } Err(e) => { return 36; } }
    match enc.get_u64_be(buf[..], 4) {
        Some(v) => { if v != 0x0102030405060708 { return 37; } }
        None => { return 38; }
    }

    // Bounds: None at the end and past it, Err(OutOfSpace) with dst unchanged.
    match enc.get_u16_le(buf[..], 11) { Some(v) => { return 39; } None => { } }
    match enc.get_u32_le(buf[..], 9) { Some(v) => { return 40; } None => { } }
    match enc.get_u64_le(buf[..], 5) { Some(v) => { return 41; } None => { } }
    match enc.get_u16_le(buf[..], 100) { Some(v) => { return 42; } None => { } }
    var saved: [12]u8 = [0,0,0,0,0,0,0,0,0,0,0,0];
    i = 0;
    while i < 12 { saved[i] = buf[i]; i = i + 1; }
    match enc.put_u16_le(^buf[..], 11, 1) {
        Ok() => { return 43; }
        Err(e) => { }
    }
    match enc.put_u32_be(^buf[..], 9, 1) {
        Ok() => { return 44; }
        Err(e) => { }
    }
    match enc.put_u64_be(^buf[..], 5, 1) {
        Ok() => { return 45; }
        Err(e) => { }
    }
    match enc.put_u16_le(^buf[..], 100, 1) {
        Ok() => { return 46; }
        Err(e) => { }
    }
    i = 0;
    while i < 12 {
        if buf[i] != saved[i] { return 47; }
        i = i + 1;
    }

    // Byte swaps.
    if enc.bswap16(0x1234) != 0x3412 { return 48; }
    if enc.bswap32(0x12345678) != 0x78563412 { return 49; }
    if enc.bswap64(0x0102030405060708) != 0x0807060504030201 { return 50; }
    if enc.bswap16(0) != 0 { return 51; }
    return 0;
}
