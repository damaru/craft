// expect: E601 line 9 col 21
// The failing form of a statement-position macro call reports exactly what the
// item- and expression-position forms report: the body's trap, at its own
// position, with `note: in @chk`.  Recovering from missing expressions must not
// recover from a failing assertion.
use m = include("../../std/meta.sc");

comptime fn chk(a: i32) -> token {
    return m.assert(a > 0, "negative");
}

fn main() -> i32 {
    chk(-1);
    return 0;
}
