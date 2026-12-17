// source: refs/8cc/test/noreturn.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: print("...") from the test.h driver is written as the printf
// c-note: of the same Testing text. The bodiless _Noreturn/noreturn
// c-note: declarations f1/f2 and the <stdnoreturn.h> include are dropped:
// c-note: SafeC has no bodiless function declarations outside its own
// c-note: prelude, and f1/f2 are never called. f3 is kept as written.
use io = cinclude("stdio.h");
fn f3() -> void {
}
fn testmain() -> void {
    io.printf("Testing noreturn ... ");;
}
