// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/msp.c
// tags: portable c89 needs-cpp
// c-note: the dg stack_size option is dropped; the #ifdef resolves
// c-note: to A_SIZE 16384. The bar prototype becomes an extern
// c-note: "C" declaration.
extern "C" {
    fn bar(p: ptr i32) -> void;
}
const A_SIZE: i32 = 16384;
fn foo() -> void {
    var a: [A_SIZE]i32 = [0, ..];
    bar((&a[0]) as ptr i32);
}
