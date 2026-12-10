// expect: E302 line 4 col 5
// expect: E303 line 4 col 5
fn f(x: i32) -> i32 {
    match x {
        1 => { return 10; }
        1 => { return 20; }
    };
    return 1;
}
