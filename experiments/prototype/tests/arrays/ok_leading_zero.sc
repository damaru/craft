// exit: 0
// Q35 / spec 4.3: integer literals with a leading zero are decimal; [010]u8 has length 10
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var a: [010]u8 = [010]u8{};
    var b: u8 = a[9];
    return 0;
}
