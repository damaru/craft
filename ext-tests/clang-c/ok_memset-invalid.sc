// source: refs/rust/src/llvm-project/clang/test/Sema/memset-invalid.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify whose only declarations are
// ill formed: `char memset(void);` is an incompatible redeclaration of the
// builtin memset (expected-warning + note), and char test(void) { return
// memset(); } returns the builtin call with no args. An ok_ file must be
// well formed, so the incompatible declaration is dropped and replaced by
// a plain stub fn memset_stub() -> i32 returning 0 that keeps the test
// shape (a char-returning call in a char-returning fn; c_char casts emit an
// undefined helper, so i32 stands in for char per the known gaps). test
// keeps its upstream name and now returns the stub's 0. main is added for
// run mode (the C test has none).
fn memset_stub() -> i32 { return 0; }

fn test_fn() -> i32 {
    return memset_stub();
}

fn main() -> i32 {
    if (test_fn() != 0) { return 1; }
    return 0;
}
