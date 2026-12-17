// source: refs/8cc/test/assign.c
// tags: portable c89 needs-libc needs-cpp
// c-note: test.h expect(a, b) is expanded by hand to an abort-on-mismatch
// c-note: comparison; print("...") is written as the printf of the same
// c-note: Testing text. Compound assignments keep their C form; on the
// c-note: c_char variable the operand is cast to c_char.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
fn testmain() -> void {
    io.printf("Testing compound assignment ... ");;
    var a: i32 = 0;
    a += 5;
    if (((a) as i32) != ((5) as i32)) { abort(); };
    a -= 2;
    if (((a) as i32) != ((3) as i32)) { abort(); };
    a *= 10;
    if (((a) as i32) != ((30) as i32)) { abort(); };
    a /= 2;
    if (((a) as i32) != ((15) as i32)) { abort(); };
    a %= 6;
    if (((a) as i32) != ((3) as i32)) { abort(); };
    a = 14;
    a &= 7;
    if (((a) as i32) != ((6) as i32)) { abort(); };
    a |= 8;
    if (((a) as i32) != ((14) as i32)) { abort(); };
    a ^= 3;
    if (((a) as i32) != ((13) as i32)) { abort(); };
    a <<= 2;
    if (((a) as i32) != ((52) as i32)) { abort(); };
    a >>= 2;
    if (((a) as i32) != ((13) as i32)) { abort(); };
    var b: c_char = 0 as c_char;
    b += 5 as c_char;
    if (((b) as i32) != ((5) as i32)) { abort(); };
    b -= 2 as c_char;
    if (((b) as i32) != ((3) as i32)) { abort(); };
    b *= 10 as c_char;
    if (((b) as i32) != ((30) as i32)) { abort(); };
    b /= 2 as c_char;
    if (((b) as i32) != ((15) as i32)) { abort(); };
    b %= 6 as c_char;
    if (((b) as i32) != ((3) as i32)) { abort(); };
    b = 14 as c_char;
    b &= 7 as c_char;
    if (((b) as i32) != ((6) as i32)) { abort(); };
    b |= 8 as c_char;
    if (((b) as i32) != ((14) as i32)) { abort(); };
    b ^= 3 as c_char;
    if (((b) as i32) != ((13) as i32)) { abort(); };
    b <<= 2 as c_char;
    if (((b) as i32) != ((52) as i32)) { abort(); };
    b >>= 2 as c_char;
    if (((b) as i32) != ((13) as i32)) { abort(); };
}
