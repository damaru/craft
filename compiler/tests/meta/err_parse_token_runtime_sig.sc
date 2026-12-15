// expect: E608
// ISS-218: a parsed token spliced into a run-time signature is checked like
// any generated code; a compile-time-only `token` parameter is E608.
use m = include("../../std/meta.sc");

comptime fn decls() -> token {
    const T = m.parse("fn f(x: token) -> i32 { return 0; }", m.Cat.Item);
    return quote { $T };
}

decls();

fn main() -> i32 {
    return 0;
}
