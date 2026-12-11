// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/include3.c
// tags: portable needs-cpp
// c-note: '#include COMP_INC(inc, foo.h)' expands (stringize
// c-note: macros PREINC_STR/PREINC_XSTR) to '#include
// c-note: "inc/foo.h"', resolved by hand: inc/foo.h is the
// c-note: single line 'extern int a;', inlined below. SafeC has
// c-note: no preprocessor or macro expansion. main is added.
var a: i32 = 0;

fn main() -> i32 {
    return 0;
}
