// mode: run
// ISS-147: a compile-time trap is recoverable.  `try_eval` evaluates its
// argument, returns Option.None instead of aborting on a trap, and leaves the
// inner diagnostic's text in `last_error()`.  The attempt leaves no state
// behind: the macro goes on and a later try succeeds.
use m = include("../../std/meta.sc");

comptime fn boom() -> i32 {
    error("inner oops");
    return 0;
}

comptime fn twice() -> bool {
    const R = m.try_eval(boom());
    const MSG = m.last_error();
    const S = m.try_eval(1 + 2);
    return R == Option.None && MSG == "inner oops" && S != Option.None;
}

m.static_assert(twice(), "recover, keep the message, then succeed");

fn main() -> i32 { return 0; }
