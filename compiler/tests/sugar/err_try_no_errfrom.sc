// expect: E505 line 7 col 23
// q: Q126
// No ErrorFrom(u16, u8) satisfaction exists, so the conversion at `?` is
// rejected at the operator's position.
fn h() -> Result(i32, u8) { return Result.Ok(1); }
fn g() -> Result(i32, u16) {
    const x: i32 = h()?;
    return Result.Ok(x);
}
