// warn: E303 line 9
// q: Q121
// A top-level `_` after a complete enum match is redundant; the compiler
// reports it as E303 "default arm is redundant" (Q121 gives it the meaning
// of `default`).
// warn: lint:unreachable_code line 14
enum E { A, B }
fn f(e: E) -> i32 {
    match e {
        E.A => { return 1; }
        E.B => { return 2; }
        _ => { return 0; }
    };
    return 3;
}
