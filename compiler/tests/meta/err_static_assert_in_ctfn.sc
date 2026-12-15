// The failing form of the same shape stays E601 and keeps the message,
// reported where the condition is written inside the `comptime fn` body.
// expect: E601 line 7 col 28
use m = include("../../std/meta.sc");

comptime fn chk(a: i32) -> token {
    return m.static_assert(a > 0, "negative");
}

chk(-1);

fn main() -> i32 {
    return 0;
}
