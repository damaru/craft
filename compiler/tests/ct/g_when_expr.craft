// Expression-position `when`: only the taken arm is resolved, so the
// untaken arm may name something that does not exist.
const A: i32 = when (2 > 1) { 10 } else { nope };
const B: i32 = when (false) { nope } else { 3 };
fn main() -> i32 { return A + B; }
