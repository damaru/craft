// q: Q24
fn ints(n: i32) -> i32 {
    return match n {
        0..=9 => 1,
        10..=20 => 2,
        default => 0,
    };
}

fn chars(c: char) -> i32 {
    return match c {
        'a'..='z' => 1,
        'A'..='Z' => 2,
        default => 0,
    };
}
