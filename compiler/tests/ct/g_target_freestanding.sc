// flags: --freestanding
// dump: consts
// `--freestanding` makes HOSTED false; every OS-binding capability it gates
// follows it, while the compiler-level constants stay.
use t = include("../../std/target.sc");
const HOSTED: bool = t.HOSTED;
const HOSTED_IS: bool = t.HOSTED;
const CWD: bool = t.HAS_CWD;
const ARGS: bool = t.HAS_ARGS;
const DBG: bool = t.DEBUG;
const BITS: u32 = t.PTR_BITS;
fn main() -> i32 { return 0; }
