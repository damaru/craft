// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pr66415-2.c
// tags: portable needs-cpp c99
// c-note: dg-do compile -Wformat on __builtin_printf call missing its %d argument; SafeC checker does not format-check, call kept verbatim (no argument). Line marker #24 resolved. main added (compile-only file).
use io = cinclude("stdio.h");
fn fn1() -> void {
}
fn main() -> i32 {
    io.printf("xxxxxxxxxxxxxxxxx%dxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx");
    return 0;
}
