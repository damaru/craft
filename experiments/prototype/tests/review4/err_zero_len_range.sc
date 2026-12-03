// expect: zero-length
// R4-09 (Q35): a range over a zero-length array is rejected, with a message, unless it lowers cleanly
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var z: [0]u8 = [0]u8{};
    const s: []u8 = z[0..0];
    return s.len as i32;
}
