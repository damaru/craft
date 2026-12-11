// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/nul-2.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -Wformat; the embedded-nul warning has no SafeC
// c-note: counterpart. format.h's printf resolved by hand to cinclude
// c-note: stdio.h. fmt is a str; its offsets are (raw_ptr(fmt) + K) as
// c-note: ptr const c_char.
use io = cinclude("stdio.h");

fn fumble() -> void {
    var fmt: str = "x%s\0%s\n\0abc";
    io.printf((raw_ptr(fmt) + 4) as ptr const c_char, (raw_ptr(fmt) + 8) as ptr const c_char);
}
