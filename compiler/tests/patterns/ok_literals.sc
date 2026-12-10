// q: Q24
fn ints(n: i32) -> i32 {
    return match n {
        0 => 10,
        42 => 11,
        -7 => 12,
        default => 0,
    };
}

fn chars(c: char) -> i32 {
    return match c {
        'a' => 1,
        'Z' => 2,
        '0' => 3,
        default => 0,
    };
}
