// expect: ok
// R4-10 (spec 4.3): a valid constant length still works: [5 - 3]u8 has length 2
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var z: [5 - 3]u8 = [5 - 3]u8{};
    if z.len != 2 {
        return 1;
    }
    return argc - 1;
}
