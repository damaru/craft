// expect: negative or out of range
// R4-10 (spec 4.3): a negative length from a typed constant is also an error
const K: i32 = 2;
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var z: [K - 5]u8 = [K - 5]u8{};
    return argc;
}
