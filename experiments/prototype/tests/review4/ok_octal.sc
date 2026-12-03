// expect: ok
// R4-11 (spec 5, Q35): 0o is the octal prefix; a leading 0 alone is decimal
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const a: i32 = 0o17;
    if a != 15 {
        return 1;
    }
    const b: i32 = 010;
    if b != 10 {
        return 2;
    }
    const c: u8 = 0o377;
    if c != 255 {
        return 3;
    }
    return argc - 1;
}
