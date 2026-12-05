// expect: ok
// grammar.md 2.6 (G6): all compound assignment operators, on locals, fields and indexed places.
struct Bits {
    v: u8,
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var a: u32 = 0xF0F0;
    a &= 0x0FF0;
    if a != 0x00F0 {
        return 1;
    }
    a |= 0x0F00;
    if a != 0x0FF0 {
        return 2;
    }
    a ^= 0x00FF;
    if a != 0x0F0F {
        return 3;
    }
    a <<= 4;
    if a != 0xF0F0 {
        return 4;
    }
    a >>= 8;
    if a != 0xF0 {
        return 5;
    }
    var s: i32 = -16;
    s >>= 2;
    if s != -4 {
        return 6;
    }
    var b: u8 = 1;
    const k: u32 = 7;
    b <<= k;
    if b != 128 {
        return 7;
    }
    var t: Bits = Bits { v: 3 };
    t.v |= 12;
    t.v ^= 1;
    if t.v != 14 {
        return 8;
    }
    var arr: [3]u8 = [3]u8{1, 2, 4};
    arr[1] |= 8;
    arr[2] <<= 1;
    arr[0] ^= 3;
    if arr[0] != 2 || arr[1] != 10 || arr[2] != 8 {
        return 9;
    }
    var m: i64 = 6;
    m *= 7;
    m /= 5;
    m %= 5;
    if m != 3 {
        return 10;
    }
    return 0;
}
