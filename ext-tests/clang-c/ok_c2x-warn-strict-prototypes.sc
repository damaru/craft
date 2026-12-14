// source: refs/rust/src/llvm-project/clang/test/Sema/c2x-warn-strict-prototypes.c
// tags: sema c2x
// review: fixed added the missing main, so the emitted program links
// c-note: expected-no-diagnostics upstream. The C test checks that `void f()`
// (an unprototyped declaration under -Wstrict-prototypes) and its later
// definition with `(void)` do not warn in C2x, where `()` means `(void)`.
// SafeC has no unprototyped functions and no bodiless declarations outside a
// compiler-provided unit, so `foo()` is declared as foo() -> void with a body,
// and `baz` is the single `baz(void)` form. main is added (the C test is
// -fsyntax-only and has none).
fn foo() -> void {
}

fn bar() -> void {
}

fn baz() -> void {
}

fn main() -> i32 {
    foo();
    bar();
    baz();
    return 0;
}
