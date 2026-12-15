// q: Q158
// dump: consts
// `std/target`'s intrinsic constants drive an item-level `when`: exactly one
// of the two branches declares `P`.  The host is a 64-bit target, so the
// taken branch is `P = 64`.
use t = include("../../std/target.sc");
when (t.ptr_bits() == 64) {
    const P: u64 = 64;
}
when (t.ptr_bits() == 32) {
    const P: u64 = 32;
}
const BITS: u64 = P;
fn main() -> i32 { return 0; }
