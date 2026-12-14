// source: refs/rust/src/llvm-project/clang/test/Parser/pragma-export.c
// tags: parser
// review: fixed E401: the never-written global `x` became `const`
// c-note: upstream is parser-level `#pragma export` forms (missing `(`,
// missing identifier, missing `)`, `::x`, and `f()` as the argument),
// each expected to warn and be ignored, plus `int x;`, a well-formed
// `#pragma export(x)`, and an empty `void f() {}`. SafeC has no such
// pragma, so all pragmas are dropped; `x` and `f` are kept as ordinary
// definitions (the never-written `x` as a `const`). An ok_ test cannot
// keep the expected warnings. main is
// added for the run-mode area.
const x: i32 = 0;

fn f() -> void {}

fn main() -> i32 {
    f();
    return x;
}
