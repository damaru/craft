// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr20348.c
// tags: portable needs-cpp c99
// c-note: dg-do compile (-I cpp -I cpp/inc); include_next chain
// c-note: hand-resolved: inc/pr20348-aux.h includes "pr20348.h"
// c-note: (cpp/pr20348.h, found before MIDDLE is defined, defining
// c-note: INC_PR20348_H_SEEN via inc/pr20348.h) and then, after
// c-note: #define MIDDLE, <pr20348.h> again (defining
// c-note: PR20348_H_SEEN); both #ifndef guards in the C file then
// c-note: pass. The only C content left is "int i;", written out
// c-note: directly. main added (compile-only file).
var i: c_int = 0;
fn main() -> i32 {
    return 0;
}
