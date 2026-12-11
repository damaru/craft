// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/_Pragma7.c
// tags: portable needs-cpp
// c-note: dg-do compile; TEST(x) expands via STRINGIFY (#x) to _Pragma("GCC diagnostic ignored \"-Wunused-local-typedefs\"") typedef int myint; inside bar(). SafeC has no preprocessor, no _Pragma and no #stringification, so STRINGIFY and the diagnostic pragma are dropped and the surviving typedef becomes an item-level type alias. The empty bar() body is retained as in the C source.
type myint = i32;

fn bar() {
}
