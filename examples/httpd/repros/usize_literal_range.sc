// Repro: integer literals for usize (and c_int) are range-checked against
// 65535 even on a 64-bit target. E313: integer literal 65536 is out of range
// for type 'usize'. Workaround: 1024 * 1024 (constant expression).
pub const A: usize = 65536;
fn main() -> i32 { return 0; }
