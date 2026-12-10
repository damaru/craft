// expect: E303 line 4 col 12
// q: Q121
fn f(n: i32) -> i32 {
    return match n {
        0 => 1,
        0 => 2,
        default => 0,
    };
}
