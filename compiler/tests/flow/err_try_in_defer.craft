// expect: E300 line 5
fn h() -> Result(i32, i32) { return Result.Ok(1); }
fn g() -> Result(i32, i32) {
    defer (e) {
        const x: i32 = h()?;
    }
    return Result.Ok(1);
}
