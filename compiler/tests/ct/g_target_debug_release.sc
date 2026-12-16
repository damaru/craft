// flags: --release
// dump: consts
// `--release` makes the build constant DEBUG false and leaves the rest of
// the configuration alone.
use t = include("../../std/target.sc");
const DBG: bool = t.DEBUG;
const HOSTED: bool = t.HOSTED;
const BITS: u32 = t.PTR_BITS;
fn main() -> i32 { return 0; }
