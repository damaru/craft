// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr20356.c
// tags: portable needs-cpp c99
// c-note: dg-do compile (-I cpp -I cpp/inc); include_next chain
// c-note: hand-resolved: <pr20356-aux.h> is inc/pr20356-aux.h, which
// c-note: defines INC_PR20356_H (inc/pr20356.h) and then
// c-note: #include_next <pr20356.h> (cpp/pr20356.h, defining
// c-note: PR20356_H); both #ifndef guards in the C file then pass.
// c-note: The only C content left is "int i;", written out
// c-note: directly. main added (compile-only file).
var i: c_int = 0;
fn main() -> i32 {
    return 0;
}
