// source: refs/rust/src/llvm-project/clang/test/Sema/x86-builtin-palignr.c
// tags: sema x86
// review: ok
// c-note: upstream is -fsyntax-only -verify (x86_64 and i686 runs) with a
// single expected error: _mm_alignr_pi8's byte-shift argument must be a
// constant, but test1 passes the parameter c. An ok_ file must check
// clean, so the error shape is made well formed: __m64 has no SafeC
// equivalent and flattens to i32, _mm_alignr_pi8 becomes its underlying
// __builtin_ia32_psrldqi128_byteshift stub, and the non-constant shift
// becomes the constant 0 (c is kept as a parameter to preserve the
// signature shape). #include <tmmintrin.h> is dropped (no SafeC form).
// main is added for run mode (the C test has none) and checks test1
// returns 0.
fn __builtin_ia32_psrldqi128_byteshift(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn test1(a: i32, b: i32, c: i32) -> i32 { return __builtin_ia32_psrldqi128_byteshift(a, b, 0); }
fn main() -> i32 {
    if (test1(0, 0, 0) != 0) { return 1; }
    return 0;
}
