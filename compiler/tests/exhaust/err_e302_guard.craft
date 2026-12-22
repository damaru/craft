// expect: E302 line 8 col 5
// q: Q121
// The guarded arm does not count toward exhaustiveness: E.A is still
// missing and the guard does not make the match cover it.
enum E { A, B }
fn g() -> bool { return true; }
fn f(e: E) -> i32 {
    match e {
        E.A if g() => { return 1; }
        E.B => { return 2; }
    };
    return 0;
}
