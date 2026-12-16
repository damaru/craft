// flags: --ptr-bits 32
// dump: consts
// `--ptr-bits 32` reaches the target configuration: both width constants
// flip, and an array length derived from USIZE_BITS shrinks with them.
use t = include("../../std/target.sc");
const P: u32 = t.PTR_BITS;
const U: u32 = t.USIZE_BITS;
const BYTES: [t.USIZE_BITS / 8]u8 = [1, 2, 3, 4];
fn main() -> i32 { return BYTES[0] as i32; }
