// expect: E601 line 16 col 10
// After a recovered failure the context is exactly as before it: a real error
// the macro raises later still reports (cx->trapping was put back).
use m = include("../../std/meta.sc");

comptime fn boom() -> i32 {
    error("recovered");
    return 0;
}

comptime fn later() -> bool {
    const R = m.try_eval(boom());
    if R != Option.None {
        return false;
    }
    error("the second failure still reports");
    return true;
}

m.static_assert(later(), "unreachable");

fn main() -> i32 { return 0; }
