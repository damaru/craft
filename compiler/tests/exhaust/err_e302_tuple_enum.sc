// expect: E302 line 7 col 5
// q: Q121
// Nested pattern: a tuple of an enum and an i32.  E302 names the missing
// tuple witness "(E.C, i32 ...)".
enum E { A, B, C }
fn f(t: (E, i32)) -> i32 {
    match t {
        (E.A, _) => { return 1; }
        (E.B, _) => { return 2; }
    };
    return 0;
}
