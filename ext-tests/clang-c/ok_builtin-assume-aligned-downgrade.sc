// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-assume-aligned-downgrade.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify: both calls have a non-pointer
// first argument (int / literal 1), which are expected-errors. An ok_ file
// must check clean, so the builtin becomes a stub fn(p: i32, align: i32)
// -> i32 returning p (pointers do not lower, so int* params become i32
// handles; assigning to a param is E003, so the result is returned
// instead of assigned back). Both expected-error forms normalise to a
// well-formed pointer-handle argument, keeping the alignment values
// 32 and 1. The C test() has no return on the happy path; main is added
// (C has none), calls test_fn (renamed: `test` is reserved in SafeC)
// (0, 0) for its side effect of the two stub calls, and returns 0.
fn builtin_assume_aligned(p: i32, align: i32) -> i32 { return p; }

fn test_fn(a: i32, b: i32) -> i32 {
    var r: i32 = builtin_assume_aligned(a, 32);
    r += builtin_assume_aligned(1, 1);
    return r;
}

fn main() -> i32 {
    var r: i32 = test_fn(0, 0);
    if (r != 1) { return 1; }
    return 0;
}
