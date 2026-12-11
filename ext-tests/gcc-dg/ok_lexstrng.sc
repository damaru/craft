// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/lexstrng.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do run (-trigraphs). All trigraphs, spliced
// c-note: newlines and escapes are resolved by hand to the
// c-note: values the C test compares against: str1 is
// c-note: "str  1", x is 'b' (the spliced backslash vanishes),
// c-note: t is the nine-trigraph expansion, term keeps its
// c-note: escaped quotes/backslashes. wchar_t falls back to
// c_int (the __WCHAR_TYPE__ int branch drops the typedef);
// L'w' becomes 119 and L"wide string" an ordinary str (no
// c-note: wide strings in SafeC). #if DEBUG resolved by hand
// c-note: (undefined: puts is empty, err only aborts). File-scope
// c-note: const char * become const str; indices into a str are
// c-note: u8, so checks cast the byte and a char literal to c_int.
// c-note: strcmp/abort are extern "C"; literals are bound in named consts
// c-note: for raw_ptr. main's (argc, argv) are unused, dropped.
extern "C" {
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
    fn abort() -> void;
}
const str1: str = "str  1";
const exp1: str = "str  1";
var x: c_char = 'b' as c_char;
const term: str = "\"\\\"\\";
var termc: c_char = '\'' as c_char;
const terms: str = "'";
const t: str = "\\{}#]?([|^~?#??-";
const texp: str = "\\{}#]?([|^~?#??-";
const wcharv: c_int = 119;
const wstring: str = "wide string";

fn main() -> i32 {
    if (strcmp(raw_ptr(str1) as ptr const c_char, raw_ptr(exp1) as ptr const c_char) != 0) {
        abort();
    }
    if (x != ('b' as c_char)) {
        abort();
    }
    if (strcmp(raw_ptr(t) as ptr const c_char, raw_ptr(texp) as ptr const c_char) != 0) {
        abort();
    }
    if (((term[0] as c_int) != ('"' as c_int)) || ((term[1] as c_int) != ('\\' as c_int)) || ((term[2] as c_int) != ('"' as c_int)) || ((term[3] as c_int) != ('\\' as c_int)) || ((term[4] as c_int) != ('\x00' as c_int))) {
        abort();
    }
    if ((termc as u8) != terms[0]) {
        abort();
    }
    return 0;
}
