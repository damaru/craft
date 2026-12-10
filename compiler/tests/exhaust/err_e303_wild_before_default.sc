// expect: E303 line 7 col 5
// q: Q121
// `_` before `default`: the wildcard is already the catch-all, so the
// default arm is redundant (Q121).
enum E { A, B }
fn f(e: E) -> i32 {
    match e {
        _ => { return 0; }
        default => { return 1; }
    };
    return 2;
}
