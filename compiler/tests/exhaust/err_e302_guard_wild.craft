// expect: E302 line 7 col 5
// q: Q121
// A guarded top-level `_` is not a catch-all arm; both variants are missing.
enum E { A, B }
fn g() -> bool { return true; }
fn f(e: E) -> i32 {
    match e {
        _ if g() => { return 0; }
    };
    return 1;
}
