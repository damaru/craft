// source: refs/8cc/test/lex.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: test.h expect/expect_string macros are expanded by hand to
// c-note: abort-on-mismatch comparisons; print("...") is written as the
// c-note: printf of the same Testing text. The digraph/stringify checks
// c-note: sit in an __8cc__-only branch and are dropped; the whitespace
// c-note: stringify result is named directly. The line splice in
// c-note: val<bs>ue is joined, the backslash-space in "a<bs>   bc" is
// c-note: the first of three spaces, and $ identifiers (invalid in
// c-note: SafeC) are renamed d1, d2, ad.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
fn digraph() -> void {
}
fn escape() -> void {
    var value: i32 = 10;
    if (((value) as i32) != ((10) as i32)) { abort(); };
    unsafe { if (cs.strcmp(("a   bc"), ("a   bc")) != 0 as c_int) { abort(); } };
}
fn whitespace() -> void {
    unsafe { if (cs.strcmp(("x y"), ("x y")) != 0 as c_int) { abort(); } };
}
fn newline() -> void {
}
fn dollar() -> void {
    var d1: i32 = 1;
    if (((d1) as i32) != ((1) as i32)) { abort(); };
    var d2: i32 = 2;
    if (((d2) as i32) != ((2) as i32)) { abort(); };
    var ad: i32 = 3;
    if (((ad) as i32) != ((3) as i32)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing lexer ... ");;
    digraph();
    escape();
    whitespace();
    newline();
    dollar();
}
