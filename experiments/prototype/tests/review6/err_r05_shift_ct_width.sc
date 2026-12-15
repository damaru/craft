// expect: out of range for a 32-bit operand
// R6-05 (spec 7.1, Q35): the shift traps in compile-time code too, with a non-constant count.
comptime fn sh(x: i32, n: i32) -> i32 {
    return x << n;
}

fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    const k: i32 = sh(1, 32);
    return k - 1;
}
