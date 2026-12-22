// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/BUG6.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_printf becomes io.printf from cinclude stdio.h.
// c-note: uninitialised L/D are zero-initialised, then D = L = -3 is
// c-note: sequenced (the -3 converts to c_ulong, then to f64).
use io = cinclude("stdio.h");
fn main() -> i32 {
    var L: c_ulong = 0;
    var D: f64 = 0.0;
    L = (0 - 3) as c_ulong;
    D = L as f64;
    io.printf("L=%lu, D=%g\n", L, D);
    return 0;
}
