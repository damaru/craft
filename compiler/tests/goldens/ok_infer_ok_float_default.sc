// dump: hir
// q: Q83
// An unconstrained float literal defaults to f64.
fn f() -> _ { return 1.5; }
fn g() -> f64 { return f(); }
