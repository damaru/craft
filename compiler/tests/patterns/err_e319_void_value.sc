// expect: E319 line 5 col 19
// q: Q126
fn f(r: Result(void, bool)) -> i32 {
    return match r {
        Result.Ok(1) => 0,
        default => 1,
    };
}
