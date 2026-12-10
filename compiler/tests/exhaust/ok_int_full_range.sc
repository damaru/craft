fn f(x: u8) -> i32 {
    match x {
        0..=255 => { return 1; }
    };
    return 0;
}
