// source: refs/rust/src/llvm-project/clang/test/Sema/check-increment.c
// tags: sema
// review: fixed the deref read of p into an `unsafe` local (ISS-173 E400) and noted the pointer-arithmetic emitter gap ISS-185
// c-note: expected-no-diagnostics upstream. `p++` on a `int *` is translated
// as `p = p + 1` per TRANSLATION.md. Two emitter gaps keep it from building
// (the area is in check mode, so this is recorded here rather than as xfail):
// pointer arithmetic (`p = p + 1` on a `ptr`) is E600-slice HX_BINARY
// (ISS-185), and `raw_ptr(a)` emits an undefined `sc_F7raw_ptr`.
use io = cinclude("stdio.h");

type pint = ptr i32;

fn main() -> i32 {
    var a: [5]i32 = [0, ..];
    var p: pint = raw_ptr(a);
    p = p + 1;
    // a raw-pointer read is gated on `unsafe` (ISS-173); read into a local.
    var v: i32 = 0;
    unsafe {
        v = *p;
    }
    io.printf("%d\n", v);
    return 0;
}
