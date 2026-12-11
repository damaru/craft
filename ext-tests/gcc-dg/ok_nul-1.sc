// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/nul-1.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -Wformat -Wno-format-contains-nul; the embedded-nul
// c-note: warning is suppressed and has no SafeC counterpart. format.h's
// c-note: printf resolved by hand to cinclude stdio.h. fmt is a str; its
// c-note: offsets are (raw_ptr(fmt) + K) as ptr const c_char.
use io = cinclude("stdio.h");

fn foo() -> void {
    var fmt: str = "x%s\0%s\n\0abc";
    io.printf((raw_ptr(fmt) + 4) as ptr const c_char, (raw_ptr(fmt) + 8) as ptr const c_char);
}
