// expect: E305 line 4 col 9
// ISS-684: an uncalled private inferred fn is fully type-checked.
fn sink(s: []i32) -> i32 { return 0; }
fn dead(x) -> i32 { return sink(x); }
fn main() -> i32 { return 0; }
