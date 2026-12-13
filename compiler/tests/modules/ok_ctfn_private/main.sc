// The expansion of the imported `fn @` must reach the private `fn @` it names.
include("dep.sc");

fn f() -> i32 { return mk(21); }
