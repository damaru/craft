// mode: run
// A recovered failure does not stop the macro: the trap the attempt met comes
// back as Option.None, its text is available as data in `last_error()`, and
// evaluation continues in the caller's state.  What the attempt bound is
// released at ct_catch_end (bind mark) and cx->trapping is put back, so a later
// failure still reports (err_try_eval_after_recover.sc); fuel spent by the
// attempt is charged, never refunded, and running out is E600 rather than None
// (err_try_eval_fuel.sc).
use m = include("../../std/meta.sc");

comptime fn bind_then_fail() -> i32 {
    const t: i32 = 40;
    error("late");
    return t;
}

comptime fn probe() -> bool {
    const R = m.try_eval(bind_then_fail());
    const MSG = m.last_error();
    return R == Option.None && MSG == "late";
}

m.assert(probe(), "the caller continues after a recovered failure");

fn main() -> i32 { return 0; }
