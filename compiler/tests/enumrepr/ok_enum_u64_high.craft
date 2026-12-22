// q: Q200
// A discriminant at or above 2^63 is a large unsigned value, not a negative
// one: it fits u64, and the implicit successor stays in range.
enum E: u64 { A = 9223372036854775808, B }
fn f(e: E) -> u64 { return e as u64; }
