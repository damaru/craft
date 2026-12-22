// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr16566-2.c
// tags: portable c89
// c-note: The flexible array x[] is widened to [1]i32 (only x[0] is
// c-note: read); the comma (a, a) evaluates to a and is sequenced away.
struct A {
    i: i32,
    x: [1]i32
}
fn foo(a: A) -> i32 {
    return a.x[0];
}
