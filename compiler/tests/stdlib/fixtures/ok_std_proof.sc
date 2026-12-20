// Runtime smoke test for std/proof: its descriptor names and verdict tags.
use p = include(std/proof.sc);

fn streq(a: str, b: str) -> bool {
    if a.len != b.len { return false; }
    var i: usize = 0;
    while i < a.len {
        if a[i] != b[i] { return false; }
        i = i + 1;
    }
    return true;
}

pub fn main() -> i32 {
    if !streq(p.ring_name(), "std/proof.ring") { return 1; }
    if !streq(p.calc_name(), "std/proof.calc") { return 2; }
    if p.VerdictKind.Pass != p.VerdictKind.Pass { return 3; }
    return 0;
}
