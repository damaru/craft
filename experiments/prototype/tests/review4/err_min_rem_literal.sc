// expect: MIN % -1
// R4-04 (spec 7.1): a literal MIN and -1 in an expression, the remainder form
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return argc + (-2147483648 % -1);
}
