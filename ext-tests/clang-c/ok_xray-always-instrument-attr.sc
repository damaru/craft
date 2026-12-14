// source: refs/rust/src/llvm-project/clang/test/Sema/xray-always-instrument-attr.c
// tags: sema xray
// review: ok
// c-note: upstream is -verify -std=c11: foo(void) with
// __attribute__((xray_always_instrument)) is accepted, the same
// attribute on struct a is an expected-warning (only applies to
// functions and ObjC methods), and bar with an argument is an
// expected-error (attribute takes no arguments). SafeC has no
// __attribute__((xray_always_instrument)) at all, so an ok_ file must
// be well formed while keeping the shape: the attribute is dropped
// everywhere, struct a becomes a plain struct Sxa { x: i32 }, and the
// expected-error bar keeps its no-argument shape as a plain function
// declaration (the illegal argument form is removed, not reproduced).
// main is added for run mode; the C test has none.
struct Sxa { x: i32 }
fn foo() -> void { }
fn bar() -> void { }
fn main() -> i32 {
    var v: Sxa = Sxa { x: 3 };
    foo();
    bar();
    if (v.x != 3) { return 1; }
    return 0;
}
