// expect: zero-length
// R4-09 (Q35): array-to-slice conversion of a zero-length array is rejected: it has no storage to point at
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var z: [0]u8 = [0]u8{};
    const s: []u8 = z as []u8;
    return s.len as i32;
}
