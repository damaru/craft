// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/funcptr-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_printf becomes printf from cinclude stdio.h.
// c-note: The extern function-pointer variable gp has no SafeC
// c-note: extern form, so it is defined locally as a null-initialised
// c-note: var global (its C value is supplied by another translation
// c-note: unit); the comparison against g is inside unsafe.

use io = cinclude("stdio.h");
var gp: (ptr const c_char) -> i32 = null;
fn g(d: ptr const c_char) -> i32 {
    io.printf("g");
    return 0;
}
fn f() -> void {
    var errcnt: i32 = 0;
    var ne: bool = false;
    unsafe {
        ne = gp != g;
    }
    if (ne) {
        io.printf("f");
        errcnt += 1;
    }
}
