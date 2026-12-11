// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c11-trigraphs-1.c
// tags: portable needs-cpp c99
// c-note: dg-do run -std=c11 -pedantic-errors: the whole test is
// #include "trigraphs.c" (cpp/trigraphs.c), which under C11 trigraph
// conversion turns ??/ into a line splice, ??= into #, ??(/??) into [ ],
// ??' into ^ and ??! into ||, giving a program that checks a 12-byte string
// (TWELVE via a spliced ??/n), x ^= 3 (5 -> 6) and (5 || 3) == 7, aborting
// otherwise. SafeC has no preprocessor, no #include of C code and no
// trigraph conversion, so the include is resolved by hand to that converted
// program: the spliced "0123456789\n" literal is spelled directly,
// x ??'= 3 becomes x = x ^ 3 (written (x ^ 3) as c_uchar), (5 ??! 3) != 7
// becomes (5 || 3) != 7 spelled with explicit boolean-or on i32 values, and
// abort() is declared extern "C" (as in ok_c23-trigraphs-2.sc).
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var strv: str = "0123456789\n";
    var n: usize = sizeof(str);
    var x: c_uchar = 5;
    x = (x ^ 3) as c_uchar;
    if (n != sizeof([12]c_char)) { abort(); }
    if ((x as i32) != 6) { abort(); }
    var t: i32 = 0;
    if ((5 != 0) || (3 != 0)) { t = 1; }
    if (t != 1) { abort(); }
    return 0;
}
