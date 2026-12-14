// source: refs/rust/src/llvm-project/clang/test/C/drs/dr324.c
// tags: dr c89 c99 c11 c17 c2x pedantic
// review: ok
// c-note: upstream is -verify tokenization diagnostics: unknown escapes
// \y/\d in string/char literals warn, backslash in header-name pragma is
// a path separator (Windows only), and the file ends with an unterminated
// char literal. SafeC has no such diagnostics and no trailing partial
// token shape, so the ok_ file keeps the well-formed shape: lit_str as
// local str "y" (unknown escape dropped to the char itself), lit_char
// as c_char code 121 (`x as c_char` emits undefined helper, so integer
// literal in c_char typed local instead), pragma message as an i32
// length check on the tab+text string (str has no == or length, so bytes
// checked by index: str[i] is u8). Unterminated `'t` at EOF cannot be
// represented in a well-formed file and is dropped. main added (C none).
fn main() -> i32 {
    var bad: i32 = 0;
    var lit_str: str = "y";
    var lit_char: c_char = 121;
    if ((lit_str[0] as i32) != 121) { bad += 1; }
    if ((lit_char as i32) != 121) { bad += 1; }
    var msg: str = "has a \t tab escape and an invalid d escape";
    // first bytes: 'h'=104, and tab at index 6 is 9
    if ((msg[0] as i32) != 104) { bad += 1; }
    if ((msg[6] as i32) != 9) { bad += 1; }
    return bad;
}
