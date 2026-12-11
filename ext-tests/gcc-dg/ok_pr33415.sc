// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr33415.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile; the C file starts with a UTF-8 BOM, which
// c-note: gcc must skip without complaint. SafeC has no BOM handling
// c-note: to exercise, so the function is carried over as-is; a main
// c-note: is added.
fn f() -> i32 {
    return 5;
}
fn main() -> i32 {
    return 0;
}
