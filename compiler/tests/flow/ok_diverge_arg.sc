// q: Q149
// xfail: a diverging call in argument position is not accepted yet (E300 void vs i32)
fn f(a: i32) -> i32 { return a; }
fn g() -> i32 {
    return f(trap("boom"));
}
