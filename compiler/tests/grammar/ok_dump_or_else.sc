// dump: ast
// q: SY-H3 -- level 11 is the loosest, so `1 + 2` is the whole operand
fn main() -> i32 {
    const x: i32 = 1 + 2 or else { 0 };
    return x;
}
