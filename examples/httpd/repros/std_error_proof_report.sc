// Repro: `safec build --require=tested --proof-report=text` on a program
// importing std/io fails with E503 on std/error (foreign
// sc_errno_get/sc_errno_set and the own(T) parameter in own_message are not
// admissible in proofs/contracts). `safec check` with the same flags passes,
// so the failure is in the build/proof-report path.
use io = include(std/io.sc);
fn add0(x: u8) -> u8 { return x + 0; }
theorem add0_id(x: u8) -> eq(u8, add0(x), x) by test(all());
fn main() -> i32 { return 0; }
