// q: Q126
fn empty_wild(r: Result(void, bool)) -> i32 {
    return match r {
        Result.Ok(_) => 0,
        Result.Err(b) => 1,
    };
}
