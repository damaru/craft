// source: refs/rust/src/llvm-project/clang/test/Parser/diag-crash.c
// tags: parser
// review: fixed E401 migration: read-only global `foo` became const
// c-note: upstream is -verify with two expected errors on a truncated file:
// `int foo:` (expected ';' after top level declarator) and a stray
// `#endif` with no `#if` (both preprocessor/parser diagnostics that must not
// crash). SafeC has no preprocessor #endif and no parser-error recovery to
// exercise, so ok_ keeps the well-formed shape: a single top-level `foo`
// declarator (terminated), read-only so `const foo`. main added for run mode
// (C has none).
const foo: i32 = 0;

fn main() -> i32 { return foo; }
