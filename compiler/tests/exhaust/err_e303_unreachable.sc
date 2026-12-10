// expect: E303 line 6 col 5
// q: Q121
// The second E.A arm can never match: E303 "arm 2 is unreachable".
enum E { A, B }
fn f(e: E) -> i32 {
    match e {
        E.A => { return 1; }
        E.A => { return 2; }
        E.B => { return 3; }
    };
    return 0;
}
