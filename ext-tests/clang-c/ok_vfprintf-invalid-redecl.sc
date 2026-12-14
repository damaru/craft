// source: refs/rust/src/llvm-project/clang/test/Sema/vfprintf-invalid-redecl.c
// tags: sema
// review: ok
// c-note: upstream is a single declaration `char vfprintf();` with one
// expected-warning (declaration of built-in 'vfprintf', PR4290): the
// incompatible redecl of the builtin is a warning, not an error, so
// autoconf code builds. SafeC has no varargs builtin redecl, no
// block-scope extern and no way to redeclare a library builtin; the
// ok_ file is well formed while keeping the shape: `vfprintf` becomes
// a plain stub fn with the C char-returning no-arg shape flattened to
// i32, declared once and called with no arguments. Added main (C has
// none) calling it and checking the stub result.
fn vfprintf() -> i32 { return 0; }

fn main() -> i32 {
    if (vfprintf() != 0) { return 1; }
    return 0;
}
