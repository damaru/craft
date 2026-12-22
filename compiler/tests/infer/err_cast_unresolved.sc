// expect: E311 line 5
// A cast does not determine its operand's type: `(x + y) as i64` leaves the
// scheme variable of x+y unconstrained, which is an unresolved type (E311),
// not an internal '?N' E314.
fn add(x, y) -> i64 { return (x + y) as i64; }
fn main() -> i32 { return 0; }
