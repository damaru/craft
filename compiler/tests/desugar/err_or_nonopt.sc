// expect: E300 line 6 col 22
// q: Q126
// `or` requires an Option or Result operand; an i32 is E300.
fn f() -> i32 {
    const x: i32 = 5;
    const y: i32 = x or 0;
    return y;
}
