// expect: E200 line 14
// ISS-218, Q152: a parsed declaration is private to the expansion, so the
// caller cannot name it.
use m = include("../../std/meta.sc");

comptime fn decls() -> token {
    const T = m.parse("fn hidden() -> i32 { return 1; }", m.Cat.Item);
    return quote { $T };
}

decls();

fn main() -> i32 {
    return hidden();
}
