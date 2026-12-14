// source: refs/rust/src/llvm-project/clang/test/Sema/PR2923.c
// tags: sema
// review: fixed E401: the read-only fn-pointer global cannot be `const` (E511), so its call is statement-form `unsafe`
// c-note: expected-no-diagnostics upstream; the test is a crash regression for
// deallocating a FunctionDecl with no ParmVarDecls, checked via
// `extern typeof(foo) bar;`. SafeC has no typeof and no bodiless declaration
// outside a compiler-provided unit, so `bar` is written as a function-pointer
// variable of foo's type, initialised with foo: the same "bar has foo's
// function type" property without the redeclaration that crashed clang.
// The fn-pointer global stays `var` (a `const` fn pointer is E511), so its
// call is statement-form `unsafe` (ISS-173).
fn foo(x: i32, y: i32) -> i32 {
    return x + y;
}

var bar: (i32, i32) -> i32 = foo;

fn main() -> i32 {
    unsafe { return bar(1, 2) - 3; }
}
