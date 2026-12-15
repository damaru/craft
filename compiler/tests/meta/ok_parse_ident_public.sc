// mode: run
// exit: 5
// ISS-218, Q168: the escape hatch still works.  A name built with meta.ident
// and spliced binds in the calling unit, while the parsed helper stays private.
use m = include("../../std/meta.sc");

comptime fn decls(name: str) -> token {
    const n = m.ident(name);
    return quote { fn $n() -> i32 { return 5; } };
}

decls("public_fn");

fn main() -> i32 {
    return public_fn();
}
