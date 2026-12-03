// expect: by a constant zero
// R4-14 (spec 7.1): a compound division by a constant zero is rejected at compile time
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var x: i32 = argc;
    x /= 0;
    return x;
}
