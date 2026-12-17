// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031227-1.c
// tags: portable c89
// c-note: uninitialized long locals zero-initialized (SafeC requires
// c-note: initializers). Empty loop/if bodies kept as empty blocks.
fn foo() -> void {
    var j: c_long = 0;
    var k: c_long = 0;
    var p: c_long = 0;
    var g: c_long = 0;
    while (p != 0) {
        while ((k < 0) && (j < 0)) {
        }
        if (g != 0) {
        } else if (g != 0) {
        }
    }
}
