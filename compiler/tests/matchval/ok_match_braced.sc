// q: Q83
fn pick(n: i32) -> i32 {
    return match n {
        1 => { const a = 1; a + 1 }
        default => { const b = 2; b * 2 }
    };
}
