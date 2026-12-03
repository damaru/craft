// expect: negative or out of range
// R4-10 (spec 4.3): an array length that is negative is a compile error
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var z: [3 - 4]u8 = [3 - 4]u8{};
    return argc;
}
