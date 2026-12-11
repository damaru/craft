// q: Q140
// The checker reports the operand mismatch twice, once from binary typing
// and once from the comparison checker, both at the same span.
// expect: E300 line 7 col 14
// expect: E300 line 7 col 14
fn f(a: i32, b: u8) -> bool {
    return a < b;
}
