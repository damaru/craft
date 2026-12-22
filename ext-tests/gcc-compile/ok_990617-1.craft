// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/990617-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_printf becomes io.printf from cinclude stdio.h;
// c-note: do-while(1) becomes while(true); the constant-address
// c-note: integer-to-pointer cast and dereferences are inside unsafe.
use io = cinclude("stdio.h");
fn main() -> i32 {
    while (true) {
        var l: c_long = 0;
        var p: ptr c_long = (&l) as ptr c_long;
        unsafe {
            *p = 1879048192 as c_long;
            p = p + 2;
        }
        var a0: c_int = 0;
        var a1: c_int = 0;
        unsafe {
            var addr: ptr c_uint = 1879048192 as ptr c_uint;
            a1 = addr[1] as c_int;
            a0 = addr[0] as c_int;
        }
        io.printf("%d, %d\n", a1, a0);
    }
}
