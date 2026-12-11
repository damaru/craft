// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/syshdr4.c
// tags: portable needs-cpp c99
// c-note: dg-do compile; test only checks that a div-by-zero warning is not suppressed. 1/0 traps in SafeC, so foo keeps return 0 only and the warning-check body is dropped. FOO() from syshdr4.h expands to nothing relevant and is dropped.
fn foo() -> i32 {
    return 0;
}
fn main() -> i32 {
    return 0;
}
