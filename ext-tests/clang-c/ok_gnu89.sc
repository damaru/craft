// source: refs/rust/src/llvm-project/clang/test/Sema/gnu89.c
// tags: sema gnu89
// review: ok
// c-note: upstream (-std=gnu89 -pedantic -verify) has just
// `int f(int restrict);` and `void main(void) {}` with an expected
// warning that main's return type is not int. The restrict qualifier
// has no SafeC form and is dropped (the parameter becomes a plain
// named i32, not named restrict); the void main becomes the required
// `fn main() -> i32` returning 0, which is also the added run-mode
// entry, and it calls f(0) to keep the declaration exercised.
fn f(p: i32) -> i32 {
    return p;
}

fn main() -> i32 {
    if (f(0) != 0) { return 1; }
    return 0;
}
