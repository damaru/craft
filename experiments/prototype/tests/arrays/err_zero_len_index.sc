// expect: zero-length array
// Q35: indexing a [0]T is an error
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var z: [0]u8 = [0]u8{};
    var b: u8 = z[0];
    return 0;
}
