// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/20000628-1.c
// tags: portable needs-cpp
// c-note: dg-do compile; tests that #line commands are generated properly
// c-note: even when a header includes itself. Hand-resolved: the .c includes
// c-note: 20000628-1.h, which includes 20000628-1a.h (guarded #ifndef A ->
// c-note: "int a;"), then guards itself (t20000628_1_h) and includes
// c-note: 20000628-1a.h again (guarded #ifndef B -> "int b;"), then itself
// c-note: again (guard hit, skipped) and 20000628-1a.h a third time
// c-note: (#ifndef C -> "int c;"); a fourth pass would #error. Each of a, b, c
// c-note: is declared exactly once; uninitialized C ints become zero-initialized.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
fn main() -> i32 {
  return a + b + c;
}
