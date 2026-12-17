// q: Q121
// A last `default` arm keeps a partial enum match exhaustive (Q121).
// warn: lint:unreachable_code line 10
enum E { A, B, C }
fn f(e: E) -> i32 {
    match e {
        E.A => { return 1; }
        default => { return 0; }
    };
    return 2;
}
