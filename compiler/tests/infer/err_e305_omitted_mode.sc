// expect: E305 line 4 col 6
// An omitted parameter type may not be inferred to a slice.
fn sink(s: []i32) -> i32 { return 0; }
fn f(x) -> i32 { return sink(x); }
