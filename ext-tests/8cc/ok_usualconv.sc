// source: refs/8cc/test/usualconv.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect(a, b) is expanded by hand to an abort-on-mismatch
// c-note: comparison; print("...") is written as the printf of the same
// c-note: Testing text. sizeof of a promoted binary expression is
// c-note: written as sizeof of the promoted type (bool/char operands
// c-note: promote to i32, with long to c_long and double to f64).
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
fn test_usual_conv() -> void {
    if (((sizeof(bool)) as usize) != ((1) as usize)) { abort(); };
    if (((sizeof(c_char)) as usize) != ((1) as usize)) { abort(); };
    if (((sizeof(i32)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(i32)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(i32)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(i32)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof(c_long)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof(f64)) as usize) != ((8) as usize)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing usual conversion ... ");;
    test_usual_conv();
}
