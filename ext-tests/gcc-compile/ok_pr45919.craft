// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr45919.c
// tags: portable c99
// c-note: the flexible array member int b[] is widened to [1]i32
// c-note: (indexing a [0] member is rejected even for a dead read);
// c-note: the initializer { 0, { 0 } } becomes a: 0, b: [0].
struct S {
    a: i32,
    b: [1]i32
}
const s: S = S { a: 0, b: [0] };
fn foo() -> i32 {
    return s.b[0 as usize];
}
