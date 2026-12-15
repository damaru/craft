// expect: E607 line 10 col 36
// underlying_of of an enum declared without `: T` is E607.
use m = include("../../std/meta.sc");

enum E {
    A,
}

comptime fn u(T: type) -> usize {
    const U: type = m.underlying_of(T);
    return 0;
}

const N: usize = u(E);

fn main() -> i32 {
    return 0;
}
