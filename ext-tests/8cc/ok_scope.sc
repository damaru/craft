// source: refs/8cc/test/scope.c
// tags: portable c89 needs-libc needs-cpp
// c-note: test.h expect(a, b) is expanded by hand to an abort-on-mismatch
// c-note: comparison; print("...") is written as the printf of the same
// c-note: Testing text. SafeC forbids shadowing an outer local, so the
// c-note: inner a declarations are renamed a_in/a_in2 (the first inner
// c-note: block gains the expect its value implies).
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
fn testmain() -> void {
    io.printf("Testing scope ... ");;
    var a: i32 = 31;
    {
        var a_in: i32 = 64;
        if (((a_in) as i32) != ((64) as i32)) { abort(); };
    }
    if (((a) as i32) != ((31) as i32)) { abort(); };
    {
        var a_in2: i32 = 64;
        if (((a_in2) as i32) != ((64) as i32)) { abort(); };
    }
}
