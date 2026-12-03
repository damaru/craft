// expect: out of range for a 32-bit operand
// R6-05 (spec 7.1, Q35): a constant shift count not below the width traps, so it is a compile error.
fn main(argc: i32, argv: slice(_, ptr u8)) -> i32 {
    return (argc << 32) - 1;
}
