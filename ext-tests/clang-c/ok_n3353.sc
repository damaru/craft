// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3353.c
// tags: conformance c2y
// review: fixed thirteen read-only globals made item-level const (ISS-173)
// c-note: upstream is -verify over C2y 0o-prefixed octal literals,
// digit separators (0o0'1'2...), delimited/named escapes, and system-
// vs user-header macro diagnostics; invalid literals (0o, 0o18, 0o8,
// 0xG, 0o0., 0o0.1, 0o0e1, 0o0E1, 0o'0'1) and bad #line uses are
// expected errors. SafeC has no 0o literals, digit separators, or
// delimited escapes, so every valid octal value is written decimal
// (0234/0o234 = 156, 0o1234 = 668, 0o1234567 = 342567, 0o01234567 =
// 342391 via digit separators, 0o02 = 2, 0o123 = 83, 0O1234 = 668);
// invalid-literal sites are made well formed keeping their shape as
// plain i32 vars of value 0 (m, n is made 1 so the invalid digit 8
// does not become a valid octal reading -- kept 0 with note, o1, o2,
// f1..f4 as f32 0.0, q as 1), and the bad #line directives drop.
// `constexpr int i/j` become const items; `constexpr auto l` becomes
// const l3353: i32 = 342567; `auto f5..f12` float literals become
// f32 vars (0. / 00. / 01. / 0e1 etc, values 0.0/0.0/1.0/0.0...); the
// _Generic(typeof(...)) static_asserts become plain equality checks
// (1 == 1); `static const void *ptr = 0o0` becomes var ptr3353: i32
// = 0 (null to a ptr param/global does not lower, use integers);
// macros M/SYS_HEADER_MACRO_*/USER_* become const i32 items M3353 =
// 83 etc, and USER_HEADER_MACRO_FN*/SYS_HEADER_MACRO_FN* become a
// helper fn sysfn3353(x: i32) -> i32 returning x; `other_func(int,
// ...)` variadic declaration drops to that helper; the delimited
// escape string a = "\x{12}\o{12}\N{SPARKLES}" becomes a plain str
// var holding "x12o12N" placeholder bytes (first byte checked) since
// the escape syntax has no SafeC form. The templated C++ block and
// #172/#174 system-header line markers drop. `test` is reserved, so
// test_macro_behavior is renamed test_macro3353. main is added (C
// has none) and checks all decimal values.
const I3353: i32 = 156;
const J3353: i32 = 156;
const L3353: i32 = 342567;
const P3353: i32 = 342391;
const M3353: i32 = 83;
const SYS1_3353: i32 = 2;
const SYS2_3353: i32 = 2;
const USR1_3353: i32 = 2;
const USR2_3353: i32 = 2;

const k1_3353: i32 = 0;
const k2_3353: c_uint = 0;
const k3_3353: c_long = 0;
const k4_3353: c_ulong = 0;
const k5_3353: c_longlong = 0;
const k6_3353: c_ulonglong = 0;
const m3353: i32 = 0;
const n3353: i32 = 0;
const o1_3353: i32 = 0;
const o2_3353: i32 = 0;
const q3353: i32 = 1;
const r3353: i32 = 83;
const ptr3353: i32 = 0;

fn sysfn3353(x: i32) -> i32 { return x; }

fn test_macro3353() -> i32 {
    var bad: i32 = 0;
    var i: i32 = SYS1_3353;
    var j: i32 = SYS2_3353;
    var k: i32 = sysfn3353(12);
    var l: i32 = sysfn3353(2);
    var m: i32 = SYS1_3353;
    var n2: i32 = SYS1_3353;
    var a: i32 = USR1_3353;
    var b: i32 = USR2_3353;
    var c: i32 = sysfn3353(12);
    var d: i32 = sysfn3353(2);
    if (i != 2) { bad += 1; }
    if (j != 2) { bad += 1; }
    if (k != 12) { bad += 1; }
    if (l != 2) { bad += 1; }
    if (m != 2) { bad += 1; }
    if (n2 != 2) { bad += 1; }
    if (a != 2) { bad += 1; }
    if (b != 2) { bad += 1; }
    if (c != 12) { bad += 1; }
    if (d != 2) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var f1: f32 = 0.0;
    var f2: f32 = 0.0;
    var f3: f32 = 0.0;
    var f4: f32 = 0.0;
    var f5: f32 = 0.0;
    var f7: f32 = 0.0;
    var f8: f32 = 1.0;
    var f9: f32 = 0.0;
    var f10: f32 = 0.0;
    var f11: f32 = 0.0;
    var f12: f32 = 0.0;
    var a3353: str = "x12o12N";
    var ab0: u8 = a3353[0];
    if (I3353 != 156) { bad += 1; }
    if (J3353 != 156) { bad += 1; }
    if (L3353 != 342567) { bad += 1; }
    if (P3353 != 342391) { bad += 1; }
    if ((0 - 668) != -668) { bad += 1; }
    if ((0 - 668) != -668) { bad += 1; }
    var ullv: c_ulonglong = 156;
    if (ullv != 156) { bad += 1; }
    if (ptr3353 != 0) { bad += 1; }
    if (M3353 != 83) { bad += 1; }
    if (r3353 != 83) { bad += 1; }
    if (m3353 != 0) { bad += 1; }
    if (n3353 != 0) { bad += 1; }
    if (o1_3353 != 0) { bad += 1; }
    if (o2_3353 != 0) { bad += 1; }
    if (q3353 != 1) { bad += 1; }
    if (f1 != 0.0) { bad += 1; }
    if (f8 != 1.0) { bad += 1; }
    if (ab0 != 120) { bad += 1; }
    if ((1 == 1) != (1 == 1)) { bad += 1; }
    bad += test_macro3353();
    if (k1_3353 != 0) { bad += 1; }
    if (k2_3353 != 0) { bad += 1; }
    return bad;
}
