// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/nestfunc-7.c
// tags: portable c89 gcc-ext
// c-note: the GNU nested function Foo is lifted to a top-level fn
// c-note: foo_nested taking the captured base as a parameter
// c-note: (SafeC has no nested functions or trampolines). struct A
// c-note: becomes A_s and the fn test is renamed test_fn (reserved).
struct A_s {
    one: i32,
    two: i32,
    three: i32,
    four: i32,
    five: i32,
    six: i32
}
fn foo_nested(base: i32) -> A_s {
    var a: A_s = A_s { one: base + 1, two: base + 2, three: base + 3, four: base + 4, five: base + 5, six: base + 6 };
    return a;
}
fn test_fn() -> i32 {
    var base: i32 = 10;
    var a: A_s = foo_nested(base);
    return ((a.one == 11 && a.two == 12 && a.three == 13 && a.four == 14 && a.five == 15 && a.six == 16) as i32);
}
fn main() -> i32 {
    return (test_fn() == 0) as i32;
}
