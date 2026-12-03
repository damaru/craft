// expect: MIN / -1
// R4-04 (spec 7.1): MIN / -1 with top-level constants, and MIN % -1, are rejected at compile time
const M: i32 = -2147483648;
const N: i32 = -1;
const Q: i32 = M / N;
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return argc + Q;
}
