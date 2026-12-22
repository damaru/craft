// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/compound-literal-1.c
// tags: portable c99
// c-note: the compound literal ((struct A) { 0 }) becomes a named
// c-note: local temporary whose i field is then incremented; the
// c-note: result is discarded, as in C.
struct A {
    i: i32
}
fn foo() -> void {
    var tmp: A = A { i: 0 };
    tmp.i += 1;
}
