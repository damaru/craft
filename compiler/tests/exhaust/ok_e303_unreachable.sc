// warn: E303 line 7
// q: Q121
// The second E.A arm can never match: E303 "arm 2 is unreachable".
// warn: lint:unreachable_code line 12
enum E { A, B }
fn f(e: E) -> i32 {
    match e {
        E.A => { return 1; }
        E.A => { return 2; }
        E.B => { return 3; }
    };
    return 0;
}
