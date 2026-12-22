// expect: E302 line 8 col 5
// q: Q121
// Nested pattern: a struct with an enum field.  E302 names the missing
// witness "{ e: E.C, n: i32 ... }".
enum E { A, B, C }
struct S { e: E, n: i32 }
fn f(s: S) -> i32 {
    match s {
        S { e: E.A, n: _ } => { return 1; }
        S { e: E.B, n: _ } => { return 2; }
    };
    return 0;
}
