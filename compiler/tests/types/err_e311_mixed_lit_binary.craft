// q: Q83
// ISS-212: an integer literal and a float literal in one binary have no common
// numeric type (§5 defaults, §4.8 no implicit conversions).  The diagnostic is
// E311 at the literal whose type cannot be inferred, not E300 at the operator
// naming two anonymous `?N` variables.  Compare and mixed context are the same
// rule.
// expect: E311 line 11 col 23
// expect: E311 line 12 col 23
// expect: E311 line 13 col 22
fn main() -> i32 {
    var x: i32 = (1 + 2.5) as i32;
    var y: bool = 1 < 2.5;
    var z: i32 = 1 + 2.5;
    return x;
}
