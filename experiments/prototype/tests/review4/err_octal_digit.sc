// expect: octal
// R4-11 (spec 5): 0o requires octal digits; 0o8 is an error
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const a: i32 = 0o8;
    return a + argc;
}
