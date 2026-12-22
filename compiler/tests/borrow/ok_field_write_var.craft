// mode: run
// exit: 10
// q: Q83
// §9.1: a parameter is immutable unless it is marked `var`, and a `var`
// parameter is a local binding the body may mutate.  A field of a `var`
// local or of a `var` parameter is therefore a writable place; before
// ISS-191 row 3 `s.x` resolved to the field declaration and dropped the
// base, so `var` was never seen.
struct S { x: i32 }
struct T { s: S }

fn var_param(var s: S) -> i32 {
    s.x = 1;
    return s.x;
}

fn var_param_nested(var t: T) -> i32 {
    t.s.x = 2;
    return t.s.x;
}

fn main() -> i32 {
    var s: S = S { x: 0 };
    s.x = 3;
    var t: T = T { s: s };
    t.s.x = 4;
    return s.x + var_param(s) + var_param_nested(t) + t.s.x;
}
