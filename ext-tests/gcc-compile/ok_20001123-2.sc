// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20001123-2.c
// tags: portable c89
// c-note: the bodiless void foo(void) declaration becomes an extern "C"
// c-note: declaration; the K&R-style empty-parens bar definition is typed.
extern "C" {
    fn foo() -> void;
}
fn bar() -> void {
    var len: c_uint = 0;
    for (len = 0; len < 2; len += 1) {
        foo();
    }
}