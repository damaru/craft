// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr22168.c
// tags: portable needs-cpp c99
// c-note: dg-do preprocess (-pedantic); "#if #foo(bar)" takes the
// c-note: #else branch in C (#foo is the deprecated GNU assertion
// c-note: operator, false when no assertion matches), so the content
// c-note: is "int y;". The #assert/#unassert lines are dg-warnings
// c-note: ("GCC extension") with no SafeC form, dropped. main added
// c-note: (compile-only file).
var y: c_int = 0;
fn main() -> i32 {
    return 0;
}
