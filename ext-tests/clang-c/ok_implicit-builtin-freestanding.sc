// source: refs/rust/src/llvm-project/clang/test/Sema/implicit-builtin-freestanding.c
// tags: sema freestanding
// review: fixed added main, the file did not link
// c-note: expected-no-diagnostics upstream: a user definition of malloc with a
// different signature must be accepted in freestanding mode / with -fno-builtin.
// SafeC has no builtins, so this is just the definition.
fn malloc(a: i32) -> i32 {
    return a;
}

fn main() -> i32 {
    if (malloc(7) != 7) { return 1; }
    return 0;
}
