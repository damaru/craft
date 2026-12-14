// source: refs/rust/src/llvm-project/clang/test/Sema/i386-linux-android.c
// tags: sema target
// review: fixed c-note records the sizeof/alignof emitter gap (ISS-192)
// c-note: expected-no-diagnostics upstream: on i386-linux-android long double is
// 8 bytes with 4-byte alignment, checked with the array-length trick. SafeC has
// no `long double`; f64 is the 8-byte floating type, so the size check is
// sizeof(f64) == 8. The 4-byte alignment is the i386 ABI's (a 64-bit host
// aligns f64 to 8), so main only asserts the size and that alignment is
// positive, and the C expectation is recorded here. sizeof/alignof of a
// type does not lower (E600-slice HX_SIZEOF; inside the `!=` it is reported
// as HX_BINARY, ISS-192), so this file builds no further than the emit step
// while `safec check` passes.
fn main() -> i32 {
    if (sizeof(f64) != 8) { return 1; }
    // C (i386): alignof(long double) == 4
    if (alignof(f64) == 0) { return 2; }
    return 0;
}
