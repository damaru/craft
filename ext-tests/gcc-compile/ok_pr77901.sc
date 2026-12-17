// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr77901.c
// tags: portable c89
// c-note: bar is an extern C declaration because forward prototypes
// c-note: are rejected as definitions. The *y && dereferences become
// c-note: != 0 tests inside unsafe, keeping the && short-circuit.
extern "C" {
    fn bar() -> void;
}
fn foo(x: ptr i32, y: ptr c_long) -> void {
    unsafe {
        if (((*y != (0 as c_long)) && (*x != 10) && (*x != 12) && (*y >= (0 as c_long)))) {
            bar();
        }
    }
}
