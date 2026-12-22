// source: refs/8cc/test/int.c
// tags: portable c99 needs-libc needs-cpp
// c-note: print("...") from the test.h driver is written as the printf
// c-note: of the same Testing text; the file-local expects helper and
// c-note: expectl macro are written out by hand (abort/printf/exit on
// c-note: mismatch). Large long literals above i32 range live in typed
// u64 locals, since a cast suffix
// c-note: on them (and a c_long typed local) is rejected (E313). on them is rejected (E313).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
use io = cinclude("stdio.h");
fn expects(a: c_short, b: c_short) -> void {
    if a != b {
        io.printf("Failed\n");
        io.printf("  %d expected, but got %d\n", a as c_int, b as c_int);
        exit(1 as c_int);
    }
}
fn testmain() -> void {
    io.printf("Testing long ... ");;
    var a: c_short = 10 as c_short;
    var b: c_short = 15 as c_short;
    expects(25, a + b);
    expects(20, a + (10 as c_short));
    var x: c_long = 67 as c_long;
    var y: c_long = 69 as c_long;
    if (((x) as c_long) != ((67) as c_long)) { abort(); };
    if (((x + y) as c_long) != ((136) as c_long)) { abort(); };
    if (((10 as c_long) as c_long) != ((10) as c_long)) { abort(); };
    var bigl: u64 = 4294967295;
    if (((bigl as c_long) as c_long) != ((bigl as c_long) as c_long)) { abort(); };
    var big2: u64 = 1152921504606846976;
    var big3: u64 = 1152921504606846977;
    if (((big2 as c_long) as c_long) != ((big2 as c_long) as c_long)) { abort(); };
    if ((((big2 + 1) as c_long) as c_long) != ((big3 as c_long) as c_long)) { abort(); };
}
