// warn: E303 line 9
// q: Q121
// `_` before `default`: the wildcard is already the catch-all, so the
// default arm is redundant (Q121).
// warn: lint:unreachable_code line 11
// warn: lint:unreachable_code line 13
enum E { A, B }
fn f(e: E) -> i32 {
    match e {
        _ => { return 0; }
        default => { return 1; }
    };
    return 2;
}
