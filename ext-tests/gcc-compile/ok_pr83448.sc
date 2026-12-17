// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr83448.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_snprintf is rewritten as the plain snprintf call
// c-note: (via cinclude stdio.h); the global a and b are read in unsafe
// c-note: each iteration and the size argument is cast to usize.
use io = cinclude("stdio.h");
var a: ptr c_char = null;
var b: i32 = 0;
fn foo() -> void {
    while (true) {
        var av: ptr c_char = null;
        var bv: i32 = 0;
        unsafe {
            av = a;
            bv = b;
        }
        if (bv < 0) {
            foo();
        }
        io.snprintf(av, bv as usize, "%*s", bv, "");
    }
}
