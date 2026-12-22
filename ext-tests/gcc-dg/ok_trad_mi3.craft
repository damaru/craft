// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/mi3.c
// tags: portable needs-cpp c99
// c-note: dg-do compile; test only checks the multiple-include optimization is not over-eager. Hand-expanded: mi3.def included with X=a then X=b declares int a and int b (its #ifndef NO_POSTLOAD guard does not cover the whole file), and mi3.h declares int c only on the second include (its #elif 1 branch). The tentative declarations are file-scope vars; main returns a+b+c.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
fn main() -> i32 {
    return a + b + c;
}
