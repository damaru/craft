// expect: E600 line 10 col 14
// flags: --fuel 40
// Fuel exhaustion is NOT recoverable: E600 must never become an Option.None,
// because a macro loop that hides an unbounded expansion is worse than a hard
// error.  The try_eval below is the runaway body.
use m = include("../../std/meta.sc");

comptime fn spin() -> u32 {
    var s: u32 = 0;
    while (s < 100) {
        s = s + 1;
    }
    return s;
}

comptime fn probe() -> bool {
    const R = m.try_eval(spin());
    return R != Option.None;
}

m.static_assert(probe(), "fuel must stay fatal");

fn main() -> i32 { return 0; }
