// expect: E302 line 6 col 5
// xfail: boolean patterns are rejected as reserved words (E113 at the literal), so a match listing true cannot be checked for the missing false; the compiler reports E113 line 6 col 9 instead
// q: Q121
fn f(b: bool) -> i32 {
    match b {
        true => { return 1; }
    };
    return 0;
}
