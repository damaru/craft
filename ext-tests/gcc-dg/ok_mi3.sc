// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/mi3.c
// tags: portable needs-cpp
// c-note: dg-do compile; test for over-eager multiple-include
// c-note: optimization distilled from glibc setlocale.c.
// c-note: SafeC has no preprocessor, so the includes are hand-expanded:
// c-note: with X=a then X=b, mi3.def expands to int a; and int b;
// c-note: (its #ifndef NO_POSTLOAD block only defines NO_POSTLOAD and
// c-note: does not cover the whole file, so it is no reinclude guard);
// c-note: mi3.h included twice: the first inclusion defines GUARD with
// c-note: no declaration, the second takes the #elif 1 branch and
// c-note: declares int c;. File-scope ints become zero-initialized
// c-note: item-level vars.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
fn main() -> i32 {
    return a + b + c;
}
