// q: Q126
// `?` on Result(void, E): the Ok arm has no payload and yields nothing.
fn h() -> Result(void, u8) { return Result.Ok(); }
fn g() -> Result(void, u8) {
    h()?;
    return Result.Ok();
}
