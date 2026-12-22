// dump: consts
// Q179: `T.min_value()`/`T.max_value()` fold in every position, including an
// array length.  `u8.max_value()` is 255, so `[N]u8` is a 255-element
// array.
const N: u64 = u8.max_value();
const A: [N]u8 = [..];
const M: u64 = i8.max_value();
const B: [M]i32 = [1, 2, ..];
fn main() -> i32 { return B[1]; }
