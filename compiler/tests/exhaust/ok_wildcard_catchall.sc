// q: Q121
// A top-level `_` arm is the catch-all and keeps a partial enum match
// exhaustive, exactly like `default` (Q121).
// warn: lint:unreachable_code line 11
enum E { A, B, C }
fn f(e: E) -> i32 {
    match e {
        E.A => { return 1; }
        _ => { return 0; }
    };
    return 2;
}
