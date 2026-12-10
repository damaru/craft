// expect: E313 line 6
// q: Q83
// An integer literal is range-checked after inference: 300 does not fit u8,
// and the diagnostic points at the literal.
fn f() -> u8 {
    const N: u8 = 300;
    return N;
}
