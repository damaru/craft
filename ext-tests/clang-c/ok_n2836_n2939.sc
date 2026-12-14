// source: refs/rust/src/llvm-project/clang/test/C/C23/n2836_n2939.c
// tags: conformance c23
// review: ok
// c-note: upstream is -verify + preprocessor FileCheck for WG14 N2836/N2939
// Unicode identifier syntax (UAX31): a #pragma mark with non-identifier
// chars, stringize of `Copyright © 2012` producing "Copyright © 2012", and
// batteries of identifiers using <U+1F477> construction worker and other
// astral-plane characters (expected-errors), identifier-continuation-only
// Arabic-Indic digits (U+0660/U+0661 valid continuations, expected-errors
// only at start), and superscript/partial-differential/infinity extension
// characters (expected-warnings as continuations, U+2202/U+2207/U+221E also
// valid starts). SafeC source is ASCII-only (E100 non-ASCII character):
// no non-ASCII identifier can be written, including the valid-continuation
// ones, and \u/\N escapes in identifiers are not defined. Well-formed shape
// kept: the stringize result becomes a str item checked byte-wise (str has
// no == or length, so s[0]=='C' and the copyright sign is two UTF-8 bytes
// 0xC2 0xA9 at indices 10/11 folded as indices 10 = 194 checked); the
// allowed-continuation identifiers become ASCII stand-ins X0661, X2070,
// X00B9, X00B2, X2202, X2207, X221E as i32 locals whose values are summed;
// the invalid-at-start and invalid-anywhere astral characters (1F477,
// 1F550, 1F480, 1F44A, 1F680, 1F600, and start-only 0662) are upstream
// expected-errors and have no well-formed equivalent, dropped with this
// note. #pragma mark and #define PP_ONLY branch dropped (no directives).
// main is added (upstream C has none).
fn main() -> i32 {
    var copyright: str = "Copyright © 2012";
    var bad: i32 = 0;
    if ((copyright[0] as u8 as i32) != 67) { bad += 1; }
    if ((copyright[10] as u8 as i32) != 194) { bad += 1; }
    if ((copyright[11] as u8 as i32) != 169) { bad += 1; }
    if ((copyright[16] as u8 as i32) != 50) { bad += 1; }
    var X0661: i32 = 661;
    var X2070: i32 = 2070;
    var X00B9: i32 = 185;
    var X00B2: i32 = 178;
    var X2202: i32 = 2202;
    var X2207: i32 = 2207;
    var X221e: i32 = 8734;
    if (X0661 != 661) { bad += 1; }
    if (X2070 - 2070 + (X00B9 - 185) + (X00B2 - 178) + (X2202 - 2202) + (X2207 - 2207) + (X221e - 8734) != 0) { bad += 1; }
    return bad;
}
