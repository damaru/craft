// expect: E302 line 6 col 5
// warn: E303 line 6
// A duplicated literal arm is unreachable (E303, a warning) and the match
// is still non-exhaustive (E302), so both diagnostics are expected.
fn f(x: i32) -> i32 {
    match x {
        1 => { return 10; }
        1 => { return 20; }
    };
    return 1;
}
