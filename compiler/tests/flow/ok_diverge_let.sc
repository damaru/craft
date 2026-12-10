// q: Q149
// xfail: a diverging call does not satisfy the context type yet (E300 void vs i32)
fn g() -> void {
    const x: i32 = trap("boom");
}
