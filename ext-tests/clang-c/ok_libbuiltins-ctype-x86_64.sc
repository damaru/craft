// source: refs/rust/src/llvm-project/clang/test/Sema/libbuiltins-ctype-x86_64.c
// tags: sema x86_64
// review: ok
// c-note: upstream is -emit-llvm FileCheck of the 14 ctype calls and their
// nounwind/read-only attributes; there is no expected error and no main.
// compiler/prelude/c99.sc <ctype.h> declares only isalpha/isdigit/isspace/
// toupper/tolower, so the other nine are declared in an explicit extern
// block (TRANSLATION.md foreign-code path) and all 14 are called through it.
// The (void) discards become result checks in main, added for the run-mode
// area: main is added, the C test has none. Results stay c_int (i32 is E300).
extern "C" {
    fn isalnum(c: c_int) -> c_int;
    fn isalpha(c: c_int) -> c_int;
    fn isblank(c: c_int) -> c_int;
    fn iscntrl(c: c_int) -> c_int;
    fn isdigit(c: c_int) -> c_int;
    fn isgraph(c: c_int) -> c_int;
    fn islower(c: c_int) -> c_int;
    fn isprint(c: c_int) -> c_int;
    fn ispunct(c: c_int) -> c_int;
    fn isspace(c: c_int) -> c_int;
    fn isupper(c: c_int) -> c_int;
    fn isxdigit(c: c_int) -> c_int;
    fn tolower(c: c_int) -> c_int;
    fn toupper(c: c_int) -> c_int;
}

fn test_ctype(x: c_int) -> c_int { unsafe {
    var r: c_int = 0;
    r += isalnum(x);
    r += isalpha(x);
    r += isblank(x);
    r += iscntrl(x);
    r += isdigit(x);
    r += isgraph(x);
    r += islower(x);
    r += isprint(x);
    r += ispunct(x);
    r += isspace(x);
    r += isupper(x);
    r += isxdigit(x);
    r += tolower(x);
    r += toupper(x);
    return r;
} }

fn main() -> i32 { unsafe {
    if (isalnum(65) == 0) { return 1; }
    if (isalpha(65) == 0) { return 2; }
    if (isdigit(48) == 0) { return 3; }
    if (isspace(32) == 0) { return 4; }
    if (isprint(65) == 0) { return 5; }
    if (isgraph(65) == 0) { return 6; }
    if (ispunct(33) == 0) { return 7; }
    if (islower(97) == 0) { return 8; }
    if (isupper(65) == 0) { return 9; }
    if (isxdigit(70) == 0) { return 10; }
    if (isblank(32) == 0) { return 11; }
    if (iscntrl(1) == 0) { return 12; }
    if (tolower(65) != 97) { return 13; }
    if (toupper(97) != 65) { return 14; }
    if (test_ctype(65) == 0) { return 15; }
    return 0;
} }
