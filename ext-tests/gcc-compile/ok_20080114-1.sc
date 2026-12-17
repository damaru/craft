// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20080114-1.c
// tags: portable c89 gcc-ext
// c-note: the global named type is renamed type_g (type is reserved);
// c-note: it is a var global read inside unsafe. Both asm volatile("")
// c-note: statements are empty compiler barriers and are dropped,
// c-note: leaving the empty branches as in C.
var type_g: i32 = 0;
fn stuck(res: i32) -> void {
    var t: i32 = 0;
    unsafe {
        t = type_g;
    }
    if (t == 1) {
        if (res == 0) {
        }
    } else if (t == 0) {
        if (res == 0) {
        }
    }
}
