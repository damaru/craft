// source: refs/chibicc/test/enum.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. Local enums become
// c-note: file-scope enums with qualified members (E.A); the repeated
// c-note: member names across enums are kept and qualified. SafeC enum
// c-note: size is 1 byte (spec Q68) where C enum size is 4; the sizeof
// c-note: asserts are kept form-for-form in this check-mode area.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
enum Enum012 { zero, one, two }
enum Enum567 { five = 5, six, seven }
enum EnumMix { mzero, mfive = 5, mthree = 3, mfour }
enum EnumT { tzero, tone, ttwo }
fn main() -> i32 {
    chk(0, Enum012.zero as i32);
    chk(1, Enum012.one as i32);
    chk(2, Enum012.two as i32);
    chk(5, Enum567.five as i32);
    chk(6, Enum567.six as i32);
    chk(0, EnumMix.mzero as i32);
    chk(5, EnumMix.mfive as i32);
    chk(3, EnumMix.mthree as i32);
    chk(4, EnumMix.mfour as i32);
    chk(4, { var x: Enum012 = Enum012.zero; sizeof(typeof(x)) as i32 });
    chk(4, { var y: EnumT = EnumT.tzero; sizeof(typeof(y)) as i32 });
    var r: c_int = io.printf("OK\n");
    return 0;
}