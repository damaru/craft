// expect: E300 line 5 col 14
// q: Q126
// `or` requires an Option or Result operand.
fn f(x: i32) -> i32 {
    return x or 0;
}
