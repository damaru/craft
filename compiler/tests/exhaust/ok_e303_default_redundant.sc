// warn: E303 line 7
// q: Q121
// Every variant is listed, so the default arm is redundant (E303).
// warn: lint:unreachable_code line 12
enum E { A, B }
fn f(e: E) -> i32 {
    match e {
        E.A => { return 1; }
        E.B => { return 2; }
        default => { return 0; }
    };
    return 3;
}
