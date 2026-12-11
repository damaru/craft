// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trigraphs.c
// tags: portable needs-cpp c99
// c-note: dg-do run with -ansi; trigraphs resolved by hand: ??= is #, ??/ is backslash, ??< is {, ??> is }, and ??' is ^. TWELVE (1??/2 splices to 12) is the length of str, x ^= 3 takes 5 to 6, and (5 ??! 3) is 5|3==7. sizeof(str) on the 12-char string literal (no NUL in the C array declaration) becomes sizeof([12]c_char); abort declared as a hand-written extern.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var x: c_uchar = 5;
    if (sizeof([12]c_char) != 12) {
        abort();
    }
    x ^= 3;
    if (x != 6) {
        abort();
    }
    if ((5 | 3) != 7) {
        abort();
    }
    return 0;
}
