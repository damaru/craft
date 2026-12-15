// The expansion of the imported `comptime fn` must reach the private `comptime fn` it names.
include("dep.sc");

fn f() -> i32 { return mk(21); }
