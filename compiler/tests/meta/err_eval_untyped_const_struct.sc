// ISS-657 item 1: untyped run-time const calling an `-> expr` comptime fn that
// returns a struct via meta.eval reports E605 at the binding, not E200 on field access.
// expect: E605 line 12
use m = include("../../std/meta.sc");

struct S { x: i32 }

comptime fn mk() -> expr {
    return m.eval(quote { S { x: 1 } });
}

const y = mk();

fn main() -> i32 { return 0; }
