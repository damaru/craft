// expect: E314 line 6
// q: Q83
// ISS-170: typing the literal operand before the cast keeps the §4.8 reject:
// there is no integer-to-bool `as` row, even for a literal.
fn main() -> i32 {
    var b: bool = 1 as bool;
    return 0;
}
