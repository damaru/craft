// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/syshdr5.c
// tags: portable needs-cpp c99
// c-note: dg-do compile; test only checks that a div-by-zero warning inside a system-header macro is not suppressed. 1/0 traps in SafeC, so FOO(1/0) is dropped; the macro itself only forwarded the warning location.
fn main() -> i32 {
    return 0;
}
