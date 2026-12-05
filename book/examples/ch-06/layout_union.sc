pragma(packed)
struct WireHdr {
    kind: u8,
    len: u32,
}

union FloatBits {
    f: f32,
    u: u32,
}

fn to_bits(x: f32) -> u32 {
    const b = FloatBits { f: x };
    unsafe { return b.u; }
}

fn main() -> i32 {
    const h = WireHdr { kind: 1, len: 16 };
    const u = to_bits(1.0);
    if h.len == 16 && u != 0 { return 0; }
    return 1;
}