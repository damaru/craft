// expect: cannot negate a u8 in compile-time code
// R6-15: the compile-time unary minus names the operand type (u8), not its kind (u64)
comptime fn neg() -> u8 {
    var a: u8 = 0;
    return -a;
}

fn main() -> void {
    const k: u8 = neg();
}
