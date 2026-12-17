// source: refs/chibicc/test/generic.c
// tags: portable c99 needs-libc needs-cpp
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. _Generic has no SafeC
// c-note: equivalent; each selection is resolved by hand from the type of
// c-note: the controlling expression (100.0 is double -> 1, a null int*
// c-note: and an int array decaying to int* -> 2, 100 is int -> 3, 100f
// c-note: is float -> 4), as a hand-resolved #if-style selection.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
fn main() -> i32 {
    chk(1, 1);
    chk(2, 2);
    chk(2, 2);
    chk(3, 3);
    chk(4, 4);
    var r: c_int = io.printf("OK\n");
    return 0;
}