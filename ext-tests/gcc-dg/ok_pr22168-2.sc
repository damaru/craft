// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr22168-2.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess (-Wdeprecated); "#if #foo(bar)" takes the
// c-note: #else branch in C (#foo is the deprecated GNU assertion
// c-note: operator, false when no assertion matches), so the content
// c-note: is "int y;". The #assert/#unassert lines are dg-warnings
// c-note: with no SafeC form, dropped. main added (compile-only).
var y: c_int = 0;
fn main() -> i32 {
    return 0;
}
