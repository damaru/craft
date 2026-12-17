// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20061214-1.c
// tags: portable c89
type ull = c_ulonglong;
extern "C" {
    fn bar() -> ull;
}
fn foo(x: ptr ull) -> void {
    var y: ull = bar();
    unsafe {
        *x = *x + (y >> 32);
    }
}
