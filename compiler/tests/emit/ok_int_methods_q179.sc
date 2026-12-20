// q: Q179 Q183 Q193
// exit: 0
// End-to-end runtime test for Q179 integer methods (ISS-652, ISS-704 MD-4).

fn main() -> i32 {
    const a: u32 = 0x12345678;
    if a.swap_bytes() != 0x78563412 { return 1; }
    if a.to_le().from_le() != a { return 2; }
    if a.to_be().from_be() != a { return 3; }

    const b: u32 = 0x0000000F;
    if b.count_ones() != 4 { return 4; }
    if b.leading_zeros() != 28 { return 5; }
    if (0x00000010 as u32).trailing_zeros() != 4 { return 6; }
    if (0x80000001 as u32).rotate_left(1) != 3 { return 7; }

    const c: u8 = 250;
    if c.saturating_add(20) != 255 { return 8; }
    if (5 as u8).saturating_sub(20) != 0 { return 9; }

    match c.checked_add(10) {
        Option.Some(_) => { return 10; }
        Option.None => {}
    }
    match c.checked_add(5) {
        Option.Some(v) => { if v != 255 { return 11; } }
        Option.None => { return 12; }
    }

    if (-42 as i32).abs() != 42 { return 13; }
    if (10 as i32).abs_diff(42) != 32 { return 14; }
    if (100 as u32).isqrt() != 10 { return 15; }
    if i32.max_value() != 2147483647 { return 16; }

    const ok_u: u32 = 1234;
    match i32.checked_from(u32, ok_u) {
        Option.Some(v) => { if v != 1234 { return 17; } }
        Option.None => { return 18; }
    }
    const big_u: u32 = 3000000000;
    match i32.checked_from(u32, big_u) {
        Option.Some(_) => { return 19; }
        Option.None => {}
    }
    return 0;
}
