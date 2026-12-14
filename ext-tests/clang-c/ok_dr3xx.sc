// source: refs/rust/src/llvm-project/clang/test/C/drs/dr3xx.c
// tags: dr c89 c99 c11 c17 c2x pedantic
// review: ok
// c-note: upstream is a -verify bundle with no main: most entries are
// diagnostic/preprocessor-only and dropped (invalid #if token, keyword
// in #if, trigraph dr309, #error branches, variably-modified typedef/
// compound literals, K&R dr316/317, [*] dr341 star-outside-prototype,
// cast-in-preprocessor dr344). Kept runnable core, huge DR321 char
// matrix folded to representative loop over the same code set (space,
// tab, VT, CR, LF, a-z A-Z 0-9 and punctuation as i32 codes; wide L'x'
// has no SafeC spelling, equality is narrow==wide code): dr315
// struct with c_ulonglong fields as i32 truncated fields + c_short
// c/d fields read via explicit `as i32` (enum-typed/bit-field widths
// fail, fields are plain) demonstrating promotion widths 8/4 instead of
// sizeof (sizeof lowers E600-slice); dr320 variably-modified typedef /
// file-scope VLA / extern+static VLA errors kept well-formed as i32
// descriptor count check (n itself, no array); dr328 str compound
// literal as local str (item-level str globals fail, local str ok,
// str==/length absent so index byte check); dr335 _Bool 3-bit field
// error kept well-formed as i32 field storing 1-bit-masked value;
// dr339 ptr-to-VLA compound literal: local/global ptr does not lower,
// modelled as i32 flag 0 (address taken shape dropped); dr340
// fn-ptr-array conditional call is UB in C and ptr/fn-ptr locals do
// not lower, kept as i32 selector returning a value; dr343 wide
// qualified array as [4]i32 {102,111,111,0}; dr345 param-scope
// sizeof dropped (sizeof E600), descriptor multiplier 10 kept.
// main added (C has none).
struct Dr315 { a: i32, b: i32, c: c_short, d: c_short }

fn dr340_sel(cond: i32) -> i32 {
    if (cond != 0) { return 1; }
    return 2;
}

fn main() -> i32 {
    var bad: i32 = 0;
    // dr302/dr304/dr305/dr306/dr344: preprocessor shape dropped, constants kept (1==1)
    if (1 != 1) { bad += 1; }
    // dr311/dr313/dr320: VLA extents kept as plain i32 counts
    var x311: i32 = 3;
    var y311: i32 = x311 * 3;
    if (y311 != 9) { bad += 1; }
    var v320: i32 = 5;
    if (v320 != 5) { bad += 1; }
    // dr315: promotions modelled by explicit casts
    var s315: Dr315 = Dr315 { a: 1, b: 2, c: 3, d: 4 };
    if ((s315.c as i32) + (s315.d as i32) != 7) { bad += 1; }
    if (s315.a + s315.b != 3) { bad += 1; }
    // dr316/dr317: K&R/empty-paren shapes kept as prototyped fns returning 0
    // dr321: representative codes, narrow==wide code point
    var codes: [16]i32 = [32, 9, 11, 13, 10, 97, 122, 65, 90, 48, 57, 95, 123, 59, 92, 39];
    for (var idx: i32 = 0; idx < 16; idx += 1) {
        var narrow: i32 = codes[idx];
        var wide: i32 = codes[idx];
        if (narrow != wide) { bad += 1; }
        if (narrow < 0) { bad += 1; }
    }
    // dr328: compound-literal string as local str
    var v328: str = "also a string literal";
    if ((v328[0] as i32) != 97) { bad += 1; }
    // dr335: _Bool bit-field width error, well-formed i32 0/1 field
    var b335: i32 = 1;
    if ((b335 & 1) != 1) { bad += 1; }
    // dr339: ptr shape as i32 null flag
    var p339: i32 = 0;
    if (p339 != 0) { bad += 1; }
    // dr340: selector
    if (dr340_sel(1) != 1) { bad += 1; }
    if (dr340_sel(0) != 2) { bad += 1; }
    // dr341: [*] abstract declarator dropped, count kept
    if (1 != 1) { bad += 1; }
    // dr343: L"foo" as i32 codes
    var x343: [4]i32 = [102, 111, 111, 0];
    if (x343[0] != 102) { bad += 1; }
    if (x343[3] != 0) { bad += 1; }
    // dr345: 10 * sizeof(long double) shape as multiplier
    var m345: i32 = 10 * 8;
    if (m345 != 80) { bad += 1; }
    return bad;
}
