// expect: E300 line 10 col 52
// note: E300 line 11 col 52
// note: E300 line 12 col 40
// A type error in a two-level expansion carries the whole chain.  `inner` is
// called inside `outer`'s quote, so the `+` written in inner's quote is
// reached through both expansions: the E300 sits at the `+`, and the two
// notes name the call sites in the inner frame and in the outer frame
// (ISS-148: the typer reported E300 through diag_add, bypassing tc_err, so
// the chain tc_err attaches was never emitted).
comptime fn inner() -> token { return quote { true + 1 }; }
comptime fn outer() -> token { return quote { inner() }; }
fn main() -> i32 { const x: i32 = outer(); return x; }
