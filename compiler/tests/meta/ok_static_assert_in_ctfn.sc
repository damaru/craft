// mode: run
// q: Q147
// `static_assert` inside a `comptime fn` body reads the body's own parameter: the
// condition's syntax is written in the body, so it resolves in the body's
// block (a parameter is not a name the caller knows), while the message and
// the position stay the body's.
use m = include("../../std/meta.sc");

comptime fn chk(a: i32) -> token {
    return m.static_assert(a > 0, "negative");
}

chk(1);

fn main() -> i32 {
    return 0;
}
