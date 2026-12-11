// q: Q126
// `?` on an Option in a function returning Option: Some yields the payload,
// None returns None.
fn p() -> Option(i32) { return Option.Some(1); }
fn q() -> Option(i32) {
    const x: i32 = p()?;
    return Option.Some(x);
}
