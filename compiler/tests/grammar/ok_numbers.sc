// xfail: ported prototype case; parser gap recorded for the M1c fix batch
fn main() -> i32 {
    const a: i32 = 1_000_000;
    const b: u32 = 0xFF_ff;
    const c: u8 = 0o17;
    const d: u8 = 0b1010_1010;
    const e: i32 = 010;
    const f: u64 = 0xFFFF_FFFF_FFFF_FFFF;
    var buf: [010]u8 = [010]u8{};
    const s: slice(u8) = buf[0..2];
    const t: slice(u8) = buf[1..=3];
    const x: f64 = 1.5;
    const y: f64 = 1e9;
    const z: f64 = 2.5e-3;
    const w: f64 = 1_0.2_5E+2;
    for i in 0..3 {
        const k: i32 = i;
    }
    for j in 1..2 {
        const k: i32 = j;
    }
    return e;
}
