// expect: ok
// R4-11 (spec 5): 0b is the binary prefix
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const a: i32 = 0b1010;
    if a != 10 {
        return 1;
    }
    return argc - 1;
}
