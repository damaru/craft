// expect: MIN / -1
// R4-04 (spec 7.1): MIN / -1 with local constant operands is rejected at compile time
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const m: i32 = -2147483648;
    const n: i32 = -1;
    return argc + m / n;
}
