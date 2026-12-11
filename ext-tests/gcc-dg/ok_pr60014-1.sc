// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr60014-1.c
// tags: portable needs-cpp c99
// c-note: dg-do compile; hand-expanded #include "pr60014-1.h": X(a,b) is __LINE__; so the invocation at line 6 becomes "6;". char *should_warn = 1; (original warns -Wint-conversion; int-to-ptr kept as ptr-to-int cast of 1).
fn main() -> i32 {
    var should_warn: ptr c_char = ('\x01' as c_int) as ptr c_char;
    return 0;
}
