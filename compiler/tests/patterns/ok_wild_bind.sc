// q: Q121
fn wild(n: i32) -> i32 {
    return match n {
        _ => 7,
    };
}

fn bind(n: i32) -> i32 {
    return match n {
        x => x,
    };
}

fn nested(t: (i32, i32)) -> i32 {
    return match t {
        (_, b) => b,
    };
}
