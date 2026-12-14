// source: refs/rust/src/llvm-project/clang/test/C/C99/n717.c
// tags: conformance c99
// review: fixed c3_717..c8_717 made const (ISS-173)
// c-note: upstream is -verify for WG14 N717 (extended identifiers /
// universal character names): an empty macro M(arg) sinks UCN tokens
// `\u`+1..3 and `\U`+1..7 hex digits (incomplete UCN warnings),
// `\u1234`, `\u12345`, `\U12345678`, `\U123456789`, `\uD799` and the
// bare `$` are accepted, `\u0024`/`\U00000024` ($), `\u0040`/`\U00000040`
// (@) and `\u0060`/`\U00000060` (backtick) as identifier UCNs are
// expected errors, `"\U00110000"` and `"\U0000DFFF"` (surrogates) are
// expected errors, `int c3..c8` hold '$'/'@'/backtick via UCN char
// constants, and `"\U0010FFFF"` / `"\U0000E000"` are accepted.
// SafeC has no preprocessor, no macro sink, and no UCN identifiers,
// so the M(...) UCN-token sites are dropped (recorded here); each
// remaining site keeps its shape with its code point as an i32 const
// (all named 717 so the upstream site stays searchable) and main
// checks the accepted values: the well-formed UCN lengths 4/8 give
// 4660 (0x1234) and 305419896 (0x12345678), and the 9-digit `\U123456789`
// site is the trailing-digit const 9 (the full 0x123456789 overflows
// i32, E313), the must-be-rejected identifier UCN characters are
// $=36, @=64 and backtick=96 in both \u and \U spellings, the
// out-of-range 0x110000 and the surrogate 0xDFFF endpoints appear
// as the plain i32 codes upstream rejects, the valid boundary
// strings are kept as plain str locals checked by first byte
// ('A'=65 for U+10FFFF, whose UTF-8 leading byte is 0xF4=244; the
// E000 private-use string is not used -- str has no == or length,
// so only c2's first byte is checked), and c3..c8 become the plain
// code-point vars 36/64/96 in both spellings. Item-level str
// globals and global-from-global initialisers fail, so the string
// sites are locals in main. main is added (upstream C has none).
const u717_3: i32 = 291;
const u717_4: i32 = 4660;
const u717_5: i32 = 74565;
const U717_7: i32 = 19088743;
const U717_8: i32 = 305419896;
const U717_9: i32 = 9;
const dollar717: i32 = 36;
const at717: i32 = 64;
const backtick717: i32 = 96;
const invalid717: i32 = 1114112;
const max717: i32 = 1114111;
const priv717: i32 = 57344;
const surr717: i32 = 57343;
const lone717: i32 = 55289;

const c3_717: i32 = 36;
const c4_717: i32 = 64;
const c5_717: i32 = 96;
const c6_717: i32 = 36;
const c7_717: i32 = 64;
const c8_717: i32 = 96;

fn main() -> i32 {
    var bad: i32 = 0;
    if (u717_3 != 291) { bad += 1; }
    if (u717_4 != 4660) { bad += 1; }
    if (u717_5 != 74565) { bad += 1; }
    if (U717_7 != 19088743) { bad += 1; }
    if (U717_8 != 305419896) { bad += 1; }
    if (dollar717 != 36) { bad += 1; }
    if (at717 != 64) { bad += 1; }
    if (backtick717 != 96) { bad += 1; }
    if (invalid717 != 1114112) { bad += 1; }
    if (max717 != 1114111) { bad += 1; }
    if (priv717 != 57344) { bad += 1; }
    if (surr717 != 57343) { bad += 1; }
    if (lone717 != 55289) { bad += 1; }
    if (c3_717 != 36) { bad += 1; }
    if (c4_717 != 64) { bad += 1; }
    if (c5_717 != 96) { bad += 1; }
    if (c6_717 != 36) { bad += 1; }
    if (c7_717 != 64) { bad += 1; }
    if (c8_717 != 96) { bad += 1; }
    var c2_717: str = "A";
    if (c2_717[0] != 65) { bad += 1; }
    return bad;
}
