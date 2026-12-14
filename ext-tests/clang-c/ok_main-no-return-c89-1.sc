// source: refs/rust/src/llvm-project/clang/test/Sema/main-no-return-c89-1.c
// tags: sema c89
// review: ok
// c-note: upstream expects the C89 pedantic warning "implicit '0' return
// value from 'main' is a C99 extension" for an empty int main() under
// -std=c89 -pedantic (and no diagnostics with -Wno-main-return-type).
// SafeC's main must return a value, so the implicit 0 becomes the explicit
// `return 0;` -- the only restructuring. The C test has a main and no
// other code.
fn main() -> i32 {
    return 0;
}
