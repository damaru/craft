// q: Q199
// The generic `add` with `typeof(a + b)` and no `Add(T)` constraint.  The plan
// expected only E512; the actual compiler reports E399 for `typeof` over the
// untyped parameters `a`/`b` in the signature first, and E512 on the body's
// `a + b` because `T` has no constraint in scope.
// expect: E399 line 9 col 39
// expect: E399 line 9 col 43
// expect: E512 line 10 col 14
fn add(T: type, a: T, b: T) -> typeof(a + b) {
    return a + b;
}

fn main() -> i32 {
    return 0;
}
