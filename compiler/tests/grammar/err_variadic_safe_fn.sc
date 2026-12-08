// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// expect: E114 line 2
fn f(a: i32, ...) -> i32 { return a; }
