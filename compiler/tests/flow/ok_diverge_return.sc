// q: Q149
// xfail: a diverging call does not satisfy the result type yet (E300 void vs i32)
fn g() -> i32 {
    return trap("boom");
}
