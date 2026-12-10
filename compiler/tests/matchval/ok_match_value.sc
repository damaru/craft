// q: Q83
fn local(n: i32) -> i32 {
    const x: i32 = match n {
        1 => { 10 }
        default => { 20 }
    };
    return x;
}

fn tail(n: i32) -> i32 {
    return match n {
        1 => 10,
        default => 20
    };
}
