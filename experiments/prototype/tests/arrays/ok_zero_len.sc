// exit: 0
// spec Q35: [0]T is a type with no storage; a zero-length array can be declared and assigned.
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var z: [0]u8 = [0]u8{};
    return 0;
}
