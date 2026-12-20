// Runtime smoke test for std/target: the intrinsic constants are usable in
// run-time code and agree with the target's basic invariants.
use t = include(std/target.sc);

pub fn main() -> i32 {
    if t.PTR_BITS != 32 && t.PTR_BITS != 64 { return 1; }
    if t.USIZE_BITS != t.PTR_BITS { return 2; }
    if t.ENDIAN != t.Endian.Little && t.ENDIAN != t.Endian.Big { return 3; }
    if t.HOSTED {
        if !t.HAS_C_STDIO { return 4; }
    }
    return 0;
}
