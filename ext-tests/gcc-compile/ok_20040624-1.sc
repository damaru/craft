// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040624-1.c
// tags: portable c89
// c-note: foo() returns struct s by value; declared extern returning
// c-note: the SafeC struct type, and the result sequenced into a
// c-note: local before indexing its array field.
struct s {
    f: [1]f32
}
extern "C" {
    fn foo() -> s;
}
fn bar() -> f32 {
    var sv: s = foo();
    return sv.f[0 as usize];
}
