// expect: E511 line 7
// A `comptime fn` call in run-time position is expanded at run time's compile, so
// its argument must be a compile-time value: a parameter has none (E511).
// A `const` or a literal would work.
comptime fn twice(n: i32) -> i32 { return n * 2; }
fn main(x: i32) -> i32 {
    return twice(x);
}
