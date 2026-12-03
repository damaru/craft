// expect: remainder by a constant zero
// spec 7.1: a constant zero divisor for % is a compile error.
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return 10 % 0;
}
