// expect: E300 line 8 col 27
// q: Q126
// `?` cannot leave a defer body: exactly one E300 at the `?` and no second
// diagnostic from the sugar checker.
fn h() -> Result(i32, u8) { return Result.Ok(1); }
fn g() -> Result(i32, u8) {
    defer (e) {
        const x: i32 = h()?;
    }
    return Result.Ok(1);
}
