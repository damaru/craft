// flags: --target-key=size_usize=2 --target-key=size_isize=2
// expect: E313 line 6
// q: Q69 Q83
// The same literal is rejected when the target's usize is only 16 bits:
// the range check follows the target width.
const A: usize = 65536;
fn main() -> i32 { return 0; }
