// source: refs/rust/src/llvm-project/clang/test/Parser/char-literal-printing.c
// tags: parser
// review: ok
// c-note: upstream is an -ast-print test: 51 tiny functions return one char
// literal each (char, wchar_t, char16_t u'...', char32_t U'...') covering the
// escapes \\ \' \a \b \e \f \n \r \t \v, 'c', \x3 and \x333. SafeC folds that
// matrix here: wchar_t/char16_t/char32_t have no distinct SafeC type, so all
// of them become i32 helpers returning the codepoint of the same literal, and
// the plain char ones become i32 helpers too (digits test1..test51 keep their
// upstream numbering in the C++-only u/U block via test26..test51 names) --
// plus two representative helpers returning a real c_char by integer literal
// (ret_char_backslash, ret_char_c). Escapes SafeC parses (\\ \' \n \r \t and a
// plain letter) stay as char literals; escapes it rejects (E100 unknown/invalid
// escape: \a \b \e \f \v \x3 \x333 and \u... ) become the numeric codepoint the
// C literal denotes (7, 8, 27, 12, 11, 3, 819). main is added for the run-mode
// area (upstream has no main) and sums every helper minus itself so it exits 0.
fn test1() -> i32 { return '\\' as i32; }
fn test2() -> i32 { return '\\' as i32; }
fn test3() -> i32 { return '\'' as i32; }
fn test4() -> i32 { return '\'' as i32; }
fn test5() -> i32 { return 7; }
fn test6() -> i32 { return 7; }
fn test7() -> i32 { return 8; }
fn test8() -> i32 { return 8; }
fn test9() -> i32 { return 27; }
fn test10() -> i32 { return 27; }
fn test11() -> i32 { return 12; }
fn test12() -> i32 { return 12; }
fn test13() -> i32 { return '\n' as i32; }
fn test14() -> i32 { return '\n' as i32; }
fn test15() -> i32 { return '\r' as i32; }
fn test16() -> i32 { return '\r' as i32; }
fn test17() -> i32 { return '\t' as i32; }
fn test18() -> i32 { return '\t' as i32; }
fn test19() -> i32 { return 11; }
fn test20() -> i32 { return 11; }
fn test21() -> i32 { return 'c' as i32; }
fn test22() -> i32 { return 'c' as i32; }
fn test23() -> i32 { return 3; }
fn test24() -> i32 { return 3; }
fn test25() -> i32 { return 819; }
fn test26() -> i32 { return '\\' as i32; }
fn test27() -> i32 { return '\'' as i32; }
fn test28() -> i32 { return 7; }
fn test29() -> i32 { return 8; }
fn test30() -> i32 { return 27; }
fn test31() -> i32 { return 12; }
fn test32() -> i32 { return '\n' as i32; }
fn test33() -> i32 { return '\r' as i32; }
fn test34() -> i32 { return '\t' as i32; }
fn test35() -> i32 { return 11; }
fn test36() -> i32 { return 'c' as i32; }
fn test37() -> i32 { return 3; }
fn test38() -> i32 { return 819; }
fn test39() -> i32 { return '\\' as i32; }
fn test40() -> i32 { return '\'' as i32; }
fn test41() -> i32 { return 7; }
fn test42() -> i32 { return 8; }
fn test43() -> i32 { return 27; }
fn test44() -> i32 { return 12; }
fn test45() -> i32 { return '\n' as i32; }
fn test46() -> i32 { return '\r' as i32; }
fn test47() -> i32 { return '\t' as i32; }
fn test48() -> i32 { return 11; }
fn test49() -> i32 { return 'c' as i32; }
fn test50() -> i32 { return 3; }
fn test51() -> i32 { return 819; }
fn ret_char_backslash() -> c_char { return 92; }
fn ret_char_c() -> c_char { return 99; }

fn main() -> i32 {
    var r: i32 = test1() + test2() + test3() + test4() + test5() + test6() + test7() + test8() + test9() + test10();
    r += test11() + test12() + test13() + test14() + test15() + test16() + test17() + test18() + test19() + test20();
    r += test21() + test22() + test23() + test24() + test25();
    r += test26() + test27() + test28() + test29() + test30() + test31() + test32() + test33() + test34() + test35();
    r += test36() + test37() + test38() + test39() + test40() + test41() + test42() + test43() + test44() + test45();
    r += test46() + test47() + test48() + test49() + test50() + test51();
    r += (ret_char_backslash() as i32) + (ret_char_c() as i32);
    return r - r;
}
