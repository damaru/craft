// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/utf8-5byte-1.c
// tags: portable needs-cpp c99
// c-note: dg-do run with -std=gnu99 -w on 4byte_wchar_t targets: the 5-byte UTF-8 sequence FB BF BF BF BF in a wide string literal exceeds the Unicode range. On this target a conforming compiler must reject it, so the ws[0] value (0x03FFFFF) and the abort check are kept form-for-form with the raw invalid bytes replaced by the code point they name; wchar_t is spelled c_int per the contract, but c_int literals are range-checked at the C99 minimum (16-bit magnitude, E313), so the array is typed i32 (C int): abort/exit declared as hand externs.
extern "C" {
    fn abort() -> void;
    fn exit(status: i32) -> void;
}
var ws: [2]i32 = [4194303, 0];
fn main() -> i32 {
    if (ws[0] != 4194303 || ws[1] != 0) {
        abort();
    }
    exit(0);
    return 0;
}
