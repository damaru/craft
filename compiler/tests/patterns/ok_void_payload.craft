// q: Q126
fn empty(r: Result(void, bool)) -> i32 {
    return match r {
        Result.Ok() => 0,
        Result.Err(b) => 1,
    };
}

fn empty_default(r: Result(void, bool)) -> i32 {
    return match r {
        Result.Ok() => 0,
        default => 1,
    };
}
