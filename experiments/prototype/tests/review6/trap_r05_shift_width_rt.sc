// trap: shift count out of range
// R6-05 (spec 7.1, Q35): a run-time shift by the width of the left operand traps.
fn sh(x: i32, n: i32) -> i32 {
    return x << n;
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return sh(1, argc + 31);
}
