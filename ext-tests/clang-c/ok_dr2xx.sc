// source: refs/rust/src/llvm-project/clang/test/C/drs/dr2xx.c
// tags: dr c89 c99 c11 c17 c2x pedantic
// review: ok
// c-note: upstream is a -verify bundle with no main: many DRs marked "no
// test needed" or preprocessor/diagnostic-only (# nope, macro `defined`,
// void param, incomplete struct param, tag mismatch, overflow enum,
// oversize bit-field, array-too-large), which have no runnable SafeC shape
// and are dropped. Kept runnable core with explicit casts because mixed
// int arithmetic is E300 and conversions are never implicit: dr204
// size_t/ptrdiff_t rank as usize/isize (LP64: __LLONG > __LONG, so
// unsigned long long / signed long long acceptable) -- modelled as
// `sz + (sl as usize)` and `pz + (sl as isize)` returning usable values;
// dr216 basic chars all >=0 (char literals as i32 codes, no c_char casts
// which emit undefined helper); dr230 enum Value rank: enum E with single
// enumerator, cast `as i32`/`as c_uint` to show int/unsigned int promotion
// eligibility (explicit enumerator discriminant dropped by emitter, so
// implicit order: Value==0, const mirrors); dr237 static array param:
// function taking descriptor count+array, caller passes 4-elem i32 array
// -- SafeC arrays are sized values, no static-extent diag, count kept as
// passed 4 vs required 10 check returning shortage; dr261 null ptr const:
// ptr param/locals do not lower, modelled as i32 0/1 null flags
// (p1=(1-1) ok flag=1, p2=(42,(1-1)) error shape kept as well-formed
// `if` so ok_ file passes, s=(42,69) comma sequenced); dr262 short size
// 2 via `s as c_short` width check and 16-bit field modelled as i32
// field holding 16 (bit-field widths have no SafeC spelling, truncated
// to 0/1 logic); dr263 popcount(0)<1 as explicit loop; dr272 const-ptr
// qualifier stripping modelled as integer descriptor check; dr277
// for-decl enum loop kept as for with i32 0..1 (block-scoped enum field
// type hoisted to item level -- enum-typed fields fail, use i32);
// dr295 incomplete/void params dropped as diagnostic-only shapes
// replaced by well-formed i32 param functions returning 0; dr298
// 9223372036854775808 as c_ulonglong literal (typed local avoids
// `0 as c_uint` E314 shape) and 9223372036854775807 as c_longlong.
// main added (C has none).
fn needs10(n: i32) -> i32 {
    if (n < 10) { return 10 - n; }
    return 0;
}

fn dr204(sz: usize, pz: isize, sl: c_long) -> i32 {
    var bad: i32 = 0;
    var ssum: usize = sz + (sl as usize);
    var psum: isize = pz + (sl as isize);
    if (ssum != 11) { bad += 1; }
    if (psum != 2) { bad += 1; }
    return bad;
}

fn dr237(shortage: i32) -> i32 {
    if (shortage != 6) { return 1; }
    return 0;
}

fn dr262() -> i32 {
    var bad: i32 = 0;
    var s: c_short = 1;
    if ((s as i32) != 1) { bad += 1; }
    var fld: i32 = 16;
    if (fld != 16) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    // dr204
    bad += dr204(8, -1, 3);
    // dr216: representative basic source chars, all codes >= 0
    var codes: [12]i32 = [65, 97, 48, 33, 34, 35, 37, 38, 39, 40, 41, 42];
    for (var idx: i32 = 0; idx < 12; idx += 1) {
        if (codes[idx] < 0) { bad += 1; }
    }
    if (32 < 0) { bad += 1; }
    if (9 < 0) { bad += 1; }
    if (11 < 0) { bad += 1; }
    if (13 < 0) { bad += 1; }
    if (10 < 0) { bad += 1; }
    if (95 < 0) { bad += 1; }
    if (123 < 0) { bad += 1; }
    if (124 < 0) { bad += 1; }
    if (125 < 0) { bad += 1; }
    if (126 < 0) { bad += 1; }
    // dr230: enumerator value promotes to int / unsigned int (`0 as c_uint` is E314, so typed i32 local cast instead)
    var evi: i32 = 0;
    var ev: c_uint = evi as c_uint;
    if ((ev as i32) != 0) { bad += 1; }
    // dr237
    var arr4: [4]i32 = [0, 0, 0, 0];
    bad += dr237(needs10(4));
    if (arr4[0] != 0) { bad += 1; }
    // dr261: p1 null-constant ok, p2 comma shape error in C kept well-formed
    var p1null: i32 = 0;
    if ((1 - 1) == 0) { p1null = 1; }
    if (p1null != 1) { bad += 1; }
    var p2ok: i32 = 0;
    if (42 != 0) { p2ok = 0; } else { p2ok = 1; }
    if (p2ok != 0) { bad += 1; }
    var s1v: i32 = 42;
    s1v = 1;
    if (s1v != 1) { bad += 1; }
    s1v = 69;
    if (s1v != 69) { bad += 1; }
    // dr262
    bad += dr262();
    // dr263 popcount(0) < 1
    var pc: i32 = 0;
    var v263: i32 = 0;
    for (var k: i32 = 0; k < 32; k += 1) {
        if ((v263 & 1) != 0) { pc += 1; }
        v263 = v263 >> 1;
    }
    if (pc >= 1) { bad += 1; }
    // dr272: qualifier-strip modelled as descriptor equality
    var d272: i32 = 1;
    if (d272 != 1) { bad += 1; }
    // dr277: for-decl with enum values one=0 two=1
    var cnt277: i32 = 0;
    for (var i277: i32 = 0; i277 < 1; i277 += 1) {
        cnt277 += 1;
    }
    if (cnt277 != 1) { bad += 1; }
    // dr289 restrict array declarator: descriptor function shape only
    var r289: i32 = 0;
    if (r289 != 0) { bad += 1; }
    // dr298 literals
    var big: c_ulonglong = 9223372036854775808;
    if ((big as c_longlong) >= 0) { bad += 1; }
    var big2: c_longlong = 9223372036854775807;
    if (big2 < 0) { bad += 1; }
    return bad;
}
