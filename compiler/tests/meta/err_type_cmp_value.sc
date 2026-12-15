// expect: E501 line 12
// A type compared with a value is "type not comparable" (E501, spec/language.md
// §4.8): HX_BINARY used to fall through to the arithmetic path and report
// E601 "arithmetic on a non-integer", which named neither the comparison nor
// the reason.  E501 is the code §4.8 and rules.md G.5.4 give a comparison
// that cannot be decided.
use m = include("../../std/meta.sc");

comptime fn probe() -> i32 {
    const t: type = m.type_of(1);

    if t == 3 { return 1; }
    return 0;
}

fn main() -> i32 {
    return probe();
}
