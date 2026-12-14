// source: refs/rust/src/llvm-project/clang/test/Sema/tentative-array-decl.c
// tags: sema
// review: fixed E401 migration: 1 access to var global `foo` wrapped in the statement form `unsafe { ... }`; kept mutable (const array initialiser is ISS-186)
// c-note: upstream is one line: `int foo[];` with an expected-warning
// (tentative array definition assumed to have one element, -verify and a
// `good-no-diagnostics` variant with -Wno-tentative-definition-array).
// SafeC has no tentative/unsized array definitions, so foo becomes a
// well-formed one-element array global `var foo: [1]i32 = [0, ..];` -
// exactly the size clang assumes - keeping the name and element type.
// No main in upstream; added for run mode, returns 0 when foo[0] is 0.
var foo: [1]i32 = [0, ..];

fn main() -> i32 {
    unsafe { if (foo[0] != 0) { return 1; } }
    return 0;
}
