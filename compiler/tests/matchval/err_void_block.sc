// expect: E300 line 6 col 20
// q: Q83
fn nothing() -> void { }

fn pick() -> i32 {
    const x: i32 = { nothing(); };
    return x;
}
