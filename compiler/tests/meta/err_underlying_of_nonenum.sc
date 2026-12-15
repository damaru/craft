// expect: E607 line 10 col 36
// underlying_of of a type that is not an enum is E607.
use m = include("../../std/meta.sc");

struct S {
    pub a: i32,
}

comptime fn u(T: type) -> usize {
    const U: type = m.underlying_of(T);
    return 0;
}

const N: usize = u(S);

fn main() -> i32 {
    return 0;
}
