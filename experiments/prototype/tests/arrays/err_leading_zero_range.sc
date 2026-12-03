// expect: out of range
// [010]u8 has length 10 (decimal), so a[10] is a constant out-of-range index
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var a: [010]u8 = [010]u8{};
    var b: u8 = a[10];
    return 0;
}
