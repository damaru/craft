// dump: hir
// q: Q100
// D6: omitted parameter and return types are inferred from the body.
fn id(x) -> i32 { return x; }
fn plus1(y) { return y + 1; }
fn ans() -> _ { return plus1(41); }
