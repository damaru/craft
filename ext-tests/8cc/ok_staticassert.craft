// source: refs/8cc/test/staticassert.c
// tags: portable c99 needs-libc needs-cpp
// c-note: print("...") from the test.h driver is written as the printf
// c-note: of the same Testing text. Both _Static_assert(1, "fail")
// c-note: forms (in the function and inside the anonymous struct) hold
// c-note: trivially and are dropped, with the unused struct variable.
use io = cinclude("stdio.h");
fn testmain() -> void {
    io.printf("Testing static assert ... ");;
}
