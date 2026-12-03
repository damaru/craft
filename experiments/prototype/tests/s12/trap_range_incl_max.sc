// trap: index out of range
// m1: a[0..=UINT64_MAX] must trap, not wrap to an empty slice
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var a: [4]u8 = [4]u8{};
    var hi: u64 = 18446744073709551615;
    const s: []u8 = a[0..=hi];
    return 0;
}
