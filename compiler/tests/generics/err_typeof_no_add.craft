// q: Q199
// The generic `add` with `typeof(a + b)` and no `Add(T)` constraint: the
// signature elaborates `typeof(a + b)` through the constraint solver, and the
// body's `a + b` is E512 because `T` has no constraint in scope.
// expect: E512 line 7 col 41
// expect: E512 line 8 col 14
fn add(T: type, a: T, b: T) -> typeof(a + b) {
    return a + b;
}

fn main() -> i32 {
    return 0;
}
