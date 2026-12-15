// mode: run
// exit: 42
// q: Q167
// CM-C1: a rest parameter that gets *zero* remaining arguments is the common
// shape, and the empty slice is still bound at argv[fixed].  With one fixed
// token parameter and one fixed expr parameter the argument vector is exactly
// two slots, so the slice write used to land one element past it, over the
// arena holding the tokens already bound -- before the fix this file failed
// with "E604: splice `$f` binds a ? value".  The macro expands to $f($a), so
// main returns inc(41) == 42.
fn inc(a: i32) -> i32 { return a + 1; }

comptime fn call1(f: token, a: expr, rest: ...expr) -> token {
    return quote { $f($a) };
}

fn main() -> i32 {
    return call1(inc, 41);
}
