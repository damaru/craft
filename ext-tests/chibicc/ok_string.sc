// source: refs/chibicc/test/string.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. Unknown C escapes
// c-note: (\a \b \v \f \e, and chibicc's \j \k \l) and octal escapes become
// c-note: \xNN spellings (TI-22). Adjacent string literals are merged by
// c-note: hand (SafeC also concatenates, but merged forms keep the byte
// c-note: counts explicit). sizeof of a string literal is modelled as
// c-note: sizeof of a [N]c_char array type, since a SafeC str value has
// c-note: pointer+length size. Wide literals (L, u) have no SafeC string
// c-note: type: their sizes use the codepoint-unit array types ([N]char
// c-note: for 4-byte units, [N]c_ushort for 2-byte units) and their
// c-note: elements use the SafeC char literal of the same codepoint.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
use st = cinclude("string.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
fn main() -> i32 {
    chk(0, ""[0] as i32);
    chk(1, sizeof([1]c_char) as i32);
    chk(97, "abc"[0] as i32);
    chk(98, "abc"[1] as i32);
    chk(99, "abc"[2] as i32);
    chk(0, "abc"[3] as i32);
    chk(4, sizeof([4]c_char) as i32);
    chk(7, "\x07"[0] as i32);
    chk(8, "\x08"[0] as i32);
    chk(9, "\t"[0] as i32);
    chk(10, "\n"[0] as i32);
    chk(11, "\x0b"[0] as i32);
    chk(12, "\x0c"[0] as i32);
    chk(13, "\r"[0] as i32);
    chk(27, "\x1b"[0] as i32);
    chk(106, "j"[0] as i32);
    chk(107, "k"[0] as i32);
    chk(108, "l"[0] as i32);
    chk(7, "\x07x\n"[0] as i32);
    chk(120, "\x07x\n"[1] as i32);
    chk(10, "\x07x\n"[2] as i32);
    chk(121, "\x07x\n"[3] as i32);
    chk(0, "\0"[0] as i32);
    chk(16, "\x10"[0] as i32);
    chk(65, "\x41"[0] as i32);
    chk(104, "\x68\x30"[0] as i32);
    chk(0, "\x00"[0] as i32);
    chk(119, "\x77"[0] as i32);
    chk(7, sizeof([7]c_char) as i32);
    chk(9, sizeof([9]c_char) as i32);
    chk(0, st.strcmp("abcd\nefgh", "abcd\nefgh") as i32);
    chk(0, (!(st.strcmp("abcd", "abcd\nefgh") == 0)) as i32);
    chk(0, st.strcmp("\x090", "\t0") as i32);
    chk(16, sizeof([4]char) as i32);
    chk(28, sizeof([7]char) as i32);
    chk(28, sizeof([7]char) as i32);
    chk(14, sizeof([7]c_ushort) as i32);
    chk(14, sizeof([7]c_ushort) as i32);
    chk(97, 'a' as i32);
    chk(100, 'd' as i32);
    chk(0, '\0' as i32);
    chk(97, 'a' as i32);
    chk(100, 'd' as i32);
    chk(0, '\0' as i32);
    chk(12354, '\u{3042}' as i32);
    chk(227, "\xe3\x81\x82"[0] as i32);
    chk(129, "\xe3\x81\x82"[1] as i32);
    chk(130, "\xe3\x81\x82"[2] as i32);
    chk(0, "\xe3\x81\x82"[3] as i32);
    chk(97, "abc"[0] as i32);
    chk(98, "abc"[1] as i32);
    chk(99, "abc"[2] as i32);
    chk(0, "abc"[3] as i32);
    var r: c_int = io.printf("OK\n");
    return 0;
}