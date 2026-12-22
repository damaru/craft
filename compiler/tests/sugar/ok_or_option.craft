// q: Q126
// `or` and `or else` on Option(i32): the fallback replaces None.
fn p() -> Option(i32) { return Option.Some(1); }
fn f() -> i32 {
    const a: i32 = p() or 0;
    const b: i32 = p() or else { 0 };
    return a + b;
}
