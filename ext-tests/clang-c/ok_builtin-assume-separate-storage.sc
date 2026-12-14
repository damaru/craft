// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-assume-separate-storage.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify: the two integer-argument
// calls are expected-errors (incompatible integer to pointer conversion);
// the rest are clean void calls. An ok_ file must check clean, so
// __builtin_assume_separate_storage becomes a stub fn(a: i32, b: i32)
// -> i32 returning 1 (ptr params do not lower, so int* becomes an i32
// handle); the expected-error integer arguments normalise to the
// pointer handle 0, keeping the call shapes. nonconst() becomes a
// plain stub fn returning 0 (its void* result only fed the builtin).
// test1 returns the accumulated count; fn main() is added (C has none)
// and returns 0.
fn builtin_assume_separate_storage(a: i32, b: i32) -> i32 { return 1; }

fn nonconst() -> i32 { return 0; }

fn test1(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += builtin_assume_separate_storage(a, b);
    n += builtin_assume_separate_storage(a, nonconst());
    n += builtin_assume_separate_storage(nonconst(), a);
    n += builtin_assume_separate_storage(a, 0);
    n += builtin_assume_separate_storage(0, a);
    return n;
}

fn main() -> i32 {
    var n: i32 = test1(0, 0);
    if (n != 5) { return 1; }
    return 0;
}
