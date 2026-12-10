// dump: hir
// q: Q83
// An unconstrained integer literal defaults to i32.
fn f() -> _ { return 1; }
fn g() -> i32 { return f(); }
