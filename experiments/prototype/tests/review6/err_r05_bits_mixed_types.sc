// expect: operands of '&' have different types
// R6-05 (spec 7.1): the bitwise operators take two operands of one integer type.
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const m: u8 = 3;
    return (argc & m) as i32;
}
