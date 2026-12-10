// expect: E302 line 3 col 5
fn f(x: u8) -> i32 {
    match x {
        0..=9 => { return 1; }
    };
    return 0;
}
