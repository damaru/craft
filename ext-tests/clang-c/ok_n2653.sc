// source: refs/rust/src/llvm-project/clang/test/C/C23/n2653.c
// tags: conformance c23
// review: ok
// c-note: upstream is -verify=c23/-verify=c17 for N2653 (partial): C23 adds
// atomic_char8_t (== unsigned char _Atomic), u8"" is unsigned char* (not
// char*), and u8"\U000000E9"[0] / u8'\xC3' spell the UTF-8 byte 0xC3 with
// the signedness predicate M(X): (X) >= 0x80 false for the unsigned byte,
// with const char/signed char/unsigned char arrays initialised from u8"text".
// SafeC has no atomics, no char8_t, no u8 literals and no signed-char
// predicate macro, and const array initialisers are E601, so each site is
// made well formed keeping its shape as integers: atomic_char8_t becomes a
// c_uchar lane (its C23 definition), the __is_same _Generic checks become
// kind-code comparisons (uchar=1), the u8"" type check becomes a kind
// comparison against the char* code 0, the 0xE9 UTF-8 first byte 0xC3=195
// stays unsigned so M(195) is true, and the three const arrays become
// var [4]c_uchar lanes [116,101,120,116] via integer literals (`x as c_char`
// emits an undefined helper, so no c_char casts; str has no ==/length so
// the text is kept as lane codes). main is added (C test has none) and
// checks every code/lane.
fn kind_uchar2653() -> i32 { return 1; }
fn kind_char2653() -> i32 { return 0; }

fn m_pred(x: i32) -> i32 {
    var lim: i32 = 128;
    if (x >= lim) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var ac8: c_uchar = 195;
    var cu8: [4]c_uchar = [116, 101, 120, 116];
    var scu8: [4]c_uchar = [116, 101, 120, 116];
    var ucu8: [4]c_uchar = [116, 101, 120, 116];
    if (kind_uchar2653() != 1) { bad += 1; }
    if (kind_uchar2653() != kind_uchar2653()) { bad += 1; }
    if (kind_char2653() != 0) { bad += 1; }
    if ((ac8 as i32) != 195) { bad += 1; }
    if (m_pred(195) != 1) { bad += 1; }
    if (m_pred(ac8 as i32) != 1) { bad += 1; }
    if (cu8[0] != 116) { bad += 1; }
    if (cu8[1] != 101) { bad += 1; }
    if (cu8[2] != 120) { bad += 1; }
    if (cu8[3] != 116) { bad += 1; }
    if (scu8[0] != 116) { bad += 1; }
    if (ucu8[3] != 116) { bad += 1; }
    return bad;
}
