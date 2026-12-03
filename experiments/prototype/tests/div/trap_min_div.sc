// trap: MIN / -1
// spec 7.1: MIN / -1 for a signed type traps at run time when the operands are not constants.
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    var m: i32 = -2147483647 - 1;
    var d: i32 = argc - 2;
    return m / d;
}
