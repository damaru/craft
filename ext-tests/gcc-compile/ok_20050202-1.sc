// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050202-1.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((noreturn)) on foo is dropped; the dg
// c-note: indirect_calls requirement line is dropped.
extern "C" {
    fn foo() -> void;
}
fn g() -> void {
    var f: () -> void = foo;
    f();
    f();
}
