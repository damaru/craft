// expect: E300 line 6 col 19
// q: Q126
// The success payload and the fallback must have the same type.
fn p() -> Option(i32) { return Option.Some(1); }
fn f() -> i32 {
    return p() or true;
}
