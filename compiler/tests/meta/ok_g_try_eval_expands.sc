// mode: run
// exit: 4
// A recovered failure leaves the expansion working: the macro probes its
// argument with try_eval, falls back on None, and still emits the code the
// caller runs.
use m = include("../../std/meta.sc");

comptime fn boom() -> i32 {
    error("not usable as a value");
    return 0;
}

comptime fn pick(a: expr) -> i32 {
    if m.try_eval(a) == Option.None {
        return 0;
    }
    return quote { $a };
}

fn main() -> i32 {
    return pick(boom()) + pick(4);
}
