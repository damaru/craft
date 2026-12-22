// expect: E313 line 7
// q: Q83
// ISS-170: the cast target is not the literal's expected type, so a literal
// operand keeps its default i32 and the range rule of §5 still applies:
// 0xFFFF_FFFF as i32 is an out-of-range i32 literal, not a u32 -> i32 wrap.
fn main() -> i32 {
    var x: i32 = 0xFFFF_FFFF as i32;
    return x;
}
