// q: Q126
// expect: E300 line 7
// xfail: `?` is an unregistered HX_OTHER form today, so it reports E399 instead of E300
fn h() -> Result(i32, i32) { return Result.Ok(1); }
fn g() -> Result(i32, i32) {
    defer (e) {
        const x: i32 = h()?;
    }
    return Result.Ok(1);
}
