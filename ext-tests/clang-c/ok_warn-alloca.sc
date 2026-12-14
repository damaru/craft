// source: refs/rust/src/llvm-project/clang/test/Sema/warn-alloca.c
// tags: sema
// review: ok
// c-note: upstream is -fsyntax-only -verify -Wall/-Walloca: each of
// test1..test4 calls a different __builtin_alloca* form and carries one
// expected-warning (discouraged use); with -DSILENCE the file expects no
// diagnostics. SafeC has no __builtin_alloca* and no warnings surface, so
// each builtin becomes a stub returning the requested size (0 descriptor
// handling kept in the caller), and each test keeps its shape returning
// that size so main can check the allocation size is passed through.
// main is added (upstream has none) and checks the four sizes plus the
// SILENCE (no-warning) shape collapsed to the same well-formed calls.
fn __builtin_alloca(sz: i32) -> i32 { return sz; }
fn __builtin_alloca_with_align(sz: i32, al: i32) -> i32 {
    var bad: i32 = al * 0;
    if (al != 32) { return -1; }
    return sz + bad;
}
fn __builtin_alloca_uninitialized(sz: i32) -> i32 { return sz; }
fn __builtin_alloca_with_align_uninitialized(sz: i32, al: i32) -> i32 {
    var bad: i32 = al * 0;
    if (al != 32) { return -1; }
    return sz + bad;
}
fn test1(a: i32) -> i32 { return __builtin_alloca(a); }
fn test2(a: i32) -> i32 { return __builtin_alloca_with_align(a, 32); }
fn test3(a: i32) -> i32 { return __builtin_alloca_uninitialized(a); }
fn test4(a: i32) -> i32 { return __builtin_alloca_with_align_uninitialized(a, 32); }
fn main() -> i32 {
    var bad: i32 = 0;
    if (test1(16) != 16) { bad += 1; }
    if (test2(16) != 16) { bad += 1; }
    if (test3(24) != 24) { bad += 1; }
    if (test4(24) != 24) { bad += 1; }
    return bad;
}
