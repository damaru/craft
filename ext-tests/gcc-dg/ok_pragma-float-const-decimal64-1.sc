// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pragma-float-const-decimal64-1.c
// tags: portable needs-cpp c99
// c-note: dg-do compile (-std=gnu99 -Wunknown-pragmas, target !dfp);
// c-note: #pragma STDC FLOAT_CONST_DECIMAL64 ON carries only a
// c-note: dg-warning. SafeC has no preprocessor or #pragma, so the
// c-note: pragma is dropped by hand; the file-scope float stays a
// c-note: var (a float literal in a const initializer hits E603).
// c-note: main added (compile-only file).
var d: f64 = 1.0;
fn main() -> i32 {
    return 0;
}
