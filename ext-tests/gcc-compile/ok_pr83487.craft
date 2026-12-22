// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr83487.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((aligned)) with no argument on the empty struct
// c-note: A is dropped; the global a is copied out inside unsafe to pass
// c-note: it by value.
struct A {
}
var a: A = A {};
extern "C" {
    fn bar(a1: i32, a2: i32, a3: i32, a4: i32, a5: i32, a6: i32, a7: i32, av: A) -> void;
}
fn foo() -> void {
    var av: A = A {};
    unsafe {
        av = a;
    }
    bar(0, 1, 2, 3, 4, 5, 6, av);
}
