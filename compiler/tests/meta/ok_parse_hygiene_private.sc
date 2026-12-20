// mode: run
// ISS-218, Q152: a name declared in parsed text is private to the expansion.
// The declaration is spliced into item position and compiles; the caller
// does not name it (that is err_parse_hygiene_private.sc).
use m = include("../../std/meta.sc");

comptime fn decls() -> token {
    const T = m.parse("fn hidden() -> i32 { return 1; }", m.Cat.Item);
    return quote { $T };
}

decls();

fn main() -> i32 {
    return 0;
}
