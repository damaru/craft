// dump: hir
// The `when` inside the quoted body is decided by the imported constant's
// recorded value: the expansion folds to 1 + 100. Without the value it is an
// error node with no diagnostic at all.
include("dep.sc");

fn f() -> i32 { return pick(1); }
