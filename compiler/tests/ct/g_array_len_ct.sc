// dump: consts
// An array length is a compile-time value: a folded `max_value()` (Q179) and
// a `comptime fn` call both work, and the dump shows the lengths as values.
const N: u64 = u8.max_value();
comptime fn mk() -> u64 { return 3; }
const M: u64 = mk();
const A: [N]u8 = [..];
const B: [M]i32 = [1, 2, 3];
fn main() -> i32 { return B[0]; }
