// q: Q200
// `c_int` as the underlying type, and an alias of a fixed-width integer.
type Byte = u8;

enum Code: c_int { Ok = 0, Fail = -1 }
enum Small: Byte { None = 0, One = 1, Big = 200 }

fn code(c: Code) -> c_int { return c as c_int; }
fn small(s: Small) -> u8 { return s as u8; }
