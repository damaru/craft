// expect: E300 line 6 col 25
// q: Q126
// `or else` on an Option takes no binder: None carries no payload.
fn p() -> Option(i32) { return Option.Some(1); }
fn f() -> i32 {
    return p() or else (e) { 0 };
}
