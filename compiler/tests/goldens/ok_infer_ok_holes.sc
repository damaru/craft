// dump: hir
// q: Q100
// A written hole in a private signature is solved by the body.
fn h(x: _) -> i32 { return x; }
fn k() -> _ { return h(3); }
