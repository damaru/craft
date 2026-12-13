// q: SY-M5
fn classify(n: i32) -> i32 {
    return match n {
        1..=5 | 10..=20 => 1,
        -2..=-1 | 0 => 2,
        _ => 0,
    };
}
