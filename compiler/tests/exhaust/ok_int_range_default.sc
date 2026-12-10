fn f(x: u8) -> i32 {
    match x {
        0..=9 => { return 1; }
        default => { return 0; }
    };
    return 2;
}
