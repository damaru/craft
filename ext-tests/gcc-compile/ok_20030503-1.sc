// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030503-1.c
// tags: portable c89
// c-note: the label foo (the enclosing fn name) is renamed
// c-note: foo_lab; the goto is inside unsafe.
extern "C" {
    fn bar() -> void;
}
fn foo() -> void {
    if (1 != 0) {
        unsafe {
            goto foo_lab;
        }
    } else {
        while (true) {
            foo_lab: bar();
            return;
        }
    }
}
