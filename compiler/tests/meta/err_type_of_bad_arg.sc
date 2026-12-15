// expect: E300 line 11 col 34
// type_of does not swallow the diagnostic its argument earns, and adds no
// second one: the type checker's own error, at its real position.
use m = include("../../std/meta.sc");

comptime fn name_of(e: expr) -> str(static) {
    const U: type = m.type_of(e);
    return m.type_name(U);
}

const N: str(static) = name_of(1 + "s");

fn main() -> i32 { return 0; }
