// expect: E300 line 4 col 38
// q: Q83
fn pick(c: bool) -> i32 {
    const x: i32 = if c { 1 } else { true };
    return x;
}
