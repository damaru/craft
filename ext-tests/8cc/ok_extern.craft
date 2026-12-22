// source: refs/8cc/test/extern.c
// tags: portable c89 needs-libc needs-cpp
// c-note: test.h expect(a, b) is expanded by hand to an abort-on-mismatch
// c-note: comparison; print("...") is written as the printf of the same
// c-note: Testing text. externvar1/externvar2 are defined by the
// c-note: testmain.c driver (98/99); no driver is linked here, so the
// c-note: definitions are inlined with those values. Reads of the var
// c-note: globals are sequenced inside unsafe.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
var externvar1: i32 = 98;
var externvar2: i32 = 99;
fn testmain() -> void {
    io.printf("Testing extern ... ");;
    var g1: i32 = 0;
    var g2: i32 = 0;
    unsafe {
        g1 = externvar1;
        g2 = externvar2;
    }
    if (((g1) as i32) != ((98) as i32)) { abort(); };
    if (((g2) as i32) != ((99) as i32)) { abort(); };
}
