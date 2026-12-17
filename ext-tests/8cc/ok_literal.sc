// source: refs/8cc/test/literal.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: test.h expect/expectf/expectd/expect_string macros are
// c-note: expanded by hand to abort-on-mismatch comparisons;
// c-note: print("...") is written as the printf of the same Testing
// c-note: text. Escapes unknown to SafeC (a, b, f, v, e) and C octal
// c-note: escapes become hex escapes; \\x012 is written \\x12. Wide
// c-note: and char16/char32 literals and strings become their numeric
// c-note: values or byte-size types (u16/u32/i32 arrays in sizeof).
// c-note: Adjacent string literals are concatenated. Identifiers
// c-note: L, u, U, u8 (u8 is a SafeC prelude name) are renamed lv, uv,
// c-note: Uv, uu8. The UTF-8 identifier under __8cc__ is dropped.
// c-note: Hex float literals become their decimal values. Compound
// c-note: literals at file scope become named vars (g2v/g3v/g4v/g4av)
// c-note: whose addresses are taken in test_compound inside unsafe;
// c-note: memcmp is declared in an extern "C" block (not in c99.sc)
// c-note: and its string arguments are named str constants.
extern "C" {
    fn abort() -> void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
const wide1: str = "x\0\0\0y\0\0\0z\0\0\0\0\0\0";
const wide2: str = "x\0\0\0y\0\0\0z\0\0\0";
const u16s: str = "\x78\0\x79\0\x7A\0\0\0";
const utf8s: str = "\xE3\x81\x82\0";
const wide_str2: str = "\x42\x30\0\0x\0\0\0\0\0\0\0";
struct LitG3 { x: i32 }
struct LitG4a { y: [2]i32 }
struct LitG4 { x: c_char, z: ptr LitG4a }
struct LitCls { x: [3]i32 }
var g1: i32 = 80;
var g2v: i32 = 81;
var g2: ptr i32 = null;
var g3v: LitG3 = LitG3 { x: 82 };
var g3: ptr LitG3 = null;
var g4av: LitG4a = LitG4a { y: [84, 85] };
var g4v: LitG4 = LitG4 { x: 83 as c_char, z: null };
var g4: ptr LitG4 = null;
fn test_char() -> void {
    if ((('A' as i32) as i32) != ((65) as i32)) { abort(); };
    if ((('a' as i32) as i32) != ((97) as i32)) { abort(); };
    if ((('\x07' as i32) as i32) != ((7) as i32)) { abort(); };
    if ((('\x08' as i32) as i32) != ((8) as i32)) { abort(); };
    if ((('\x0c' as i32) as i32) != ((12) as i32)) { abort(); };
    if ((('\n' as i32) as i32) != ((10) as i32)) { abort(); };
    if ((('\r' as i32) as i32) != ((13) as i32)) { abort(); };
    if ((('\t' as i32) as i32) != ((9) as i32)) { abort(); };
    if ((('\x0b' as i32) as i32) != ((11) as i32)) { abort(); };
    if ((('\x1b' as i32) as i32) != ((27) as i32)) { abort(); };
    if ((('\0' as i32) as i32) != ((0) as i32)) { abort(); };
    if ((('\x07' as i32) as i32) != ((7) as i32)) { abort(); };
    if ((('\x0f' as i32) as i32) != ((15) as i32)) { abort(); };
    if ((('\u{9d}' as c_schar) as i32) != ((0 - 99) as i32)) { abort(); };
    if ((('\x00' as i32) as i32) != ((0) as i32)) { abort(); };
    if ((('\u{ff}' as c_schar) as i32) != ((0 - 1) as i32)) { abort(); };
    if ((('\x0f' as i32) as i32) != ((15) as i32)) { abort(); };
    if ((('\x12' as i32) as i32) != ((18) as i32)) { abort(); };
}
fn test_string() -> void {
    unsafe { if (cs.strcmp(("abc"), ("abc")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("abc"), ("abc")) != 0 as c_int) { abort(); } };
    if ((("abc"[0] as i32) as i32) != (('a' as i32) as i32)) { abort(); };
    if ((("abc"[3] as i32) as i32) != ((0) as i32)) { abort(); };
    unsafe { if (cs.strcmp(("abcd"), ("abcd")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("abcdef"), ("abcdef")) != 0 as c_int) { abort(); } };
    var expected: [16]c_char = [65 as c_char, 97 as c_char, 7 as c_char, 8 as c_char, 12 as c_char, 10 as c_char, 13 as c_char, 9 as c_char, 11 as c_char, 27 as c_char, 7 as c_char, 15 as c_char, (0 - 99) as c_char, (0 - 1) as c_char, 18 as c_char, 0];
    unsafe { if (cs.strcmp(("Aa\x07\x08\x0c\n\r\t\x0b\x1b\x07\x0f\x9d\xff\x12"), ((&expected[0]) as ptr const c_char)) != 0 as c_int) { abort(); } };
    if ((('c' as i32) as i32) != ((99) as i32)) { abort(); };
    var wc: i32 = 12354;
    if (((wc) as i32) != ((12354) as i32)) { abort(); };
    if (((wc) as i32) != ((12354) as i32)) { abort(); };
    if (((wc) as i32) != ((12354) as i32)) { abort(); };
    var lv: i32 = 1;
    var uv: i32 = 2;
    var Uv: i32 = 3;
    var uu8: i32 = 4;
    if (((lv + uv + Uv + uu8) as i32) != ((10) as i32)) { abort(); };
    var lvx: i32 = 1;
    var uvx: i32 = 2;
    var Uvx: i32 = 3;
    var uu8x: i32 = 4;
    if (((lvx + uvx + Uvx + uu8x) as i32) != ((10) as i32)) { abort(); };
}
fn test_mbstring() -> void {
    if (((sizeof([1]u16)) as usize) != ((2) as usize)) { abort(); };
    if (((sizeof([4]u16)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof([4]u16)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof([4]u16)) as usize) != ((8) as usize)) { abort(); };
    if (((sizeof([1]c_char)) as usize) != ((1) as usize)) { abort(); };
    if (((sizeof([4]c_char)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof([4]c_char)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof([4]c_char)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof([1]i32)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof([4]i32)) as usize) != ((16) as usize)) { abort(); };
    if (((sizeof([4]i32)) as usize) != ((16) as usize)) { abort(); };
    if (((sizeof([1]u32)) as usize) != ((4) as usize)) { abort(); };
    if (((sizeof([4]u32)) as usize) != ((16) as usize)) { abort(); };
    if (((sizeof([4]u32)) as usize) != ((16) as usize)) { abort(); };
    if (((sizeof([4]u32)) as usize) != ((16) as usize)) { abort(); };
    var mc: c_int = 0 as c_int;
    unsafe {
        mc = memcmp(raw_ptr(wide1) as ptr const void, raw_ptr(wide2) as ptr const void, 16 as usize);
    }
    if (((mc) as i32) != ((0) as i32)) { abort(); };
    unsafe {
        mc = memcmp(raw_ptr(wide1) as ptr const void, raw_ptr(wide2) as ptr const void, 16 as usize);
    }
    if (((mc) as i32) != ((0) as i32)) { abort(); };
    unsafe {
        mc = memcmp(raw_ptr(u16s) as ptr const void, raw_ptr(u16s) as ptr const void, 8 as usize);
    }
    if (((mc) as i32) != ((0) as i32)) { abort(); };
    if (((sizeof([4]c_char)) as usize) != ((4) as usize)) { abort(); };
    unsafe {
        mc = memcmp(raw_ptr(utf8s) as ptr const void, raw_ptr(utf8s) as ptr const void, 4 as usize);
    }
    if (((mc) as i32) != ((0) as i32)) { abort(); };
    if (((sizeof([3]i32)) as usize) != ((12) as usize)) { abort(); };
    unsafe {
        mc = memcmp(raw_ptr(wide_str2) as ptr const void, raw_ptr(wide_str2) as ptr const void, 12 as usize);
    }
    if (((mc) as i32) != ((0) as i32)) { abort(); };
}
fn test_float() -> void {
    if (((1.0) as f32) != ((1.0) as f32)) { abort(); };
    if (((1.0) as f64) != ((1.0) as f64)) { abort(); };
    if (((1.0) as f32) != ((1.0) as f32)) { abort(); };
    if (((1.0) as f32) != ((1.0) as f32)) { abort(); };
}
fn test_ucn() -> void {
    if ((('$' as i32) as i32) != ((36) as i32)) { abort(); };
    if ((('$' as i32) as i32) != ((36) as i32)) { abort(); };
    unsafe { if (cs.strcmp(("$"), ("$")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp(("$"), ("$")) != 0 as c_int) { abort(); } };
    if ((('X' as i32) as i32) != ((88) as i32)) { abort(); };
    if ((('X' as i32) as i32) != ((88) as i32)) { abort(); };
    if ((('X' as i32) as i32) != ((88) as i32)) { abort(); };
}
fn test_compound() -> void {
    var cl: i32 = 1;
    if (((cl) as i32) != ((1) as i32)) { abort(); };
    var cla: [3]i32 = [1, 2, 3];
    if (((cla[2]) as i32) != ((3) as i32)) { abort(); };
    if (((sizeof(typeof(cla))) as usize) != ((12) as usize)) { abort(); };
    var cls: LitCls = LitCls { x: [5, 6, 7] };
    if (((cls.x[1]) as i32) != ((6) as i32)) { abort(); };
    var g: i32 = 0;
    unsafe {
        g2 = (&g2v) as ptr i32;
        g3 = (&g3v) as ptr LitG3;
        g4v.z = (&g4av) as ptr LitG4a;
        g4 = (&g4v) as ptr LitG4;
        g = g1;
    }
    if (((g) as i32) != ((80) as i32)) { abort(); };
    unsafe {
        g = *g2;
    }
    if (((g) as i32) != ((81) as i32)) { abort(); };
    unsafe {
        g = (*g3).x;
    }
    if (((g) as i32) != ((82) as i32)) { abort(); };
    unsafe {
        g = (*g4).x as i32;
    }
    if (((g) as i32) != ((83) as i32)) { abort(); };
    unsafe {
        g = (*(*g4).z).y[0];
    }
    if (((g) as i32) != ((84) as i32)) { abort(); };
    unsafe {
        g = (*(*g4).z).y[1];
    }
    if (((g) as i32) != ((85) as i32)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing literal ... ");;
    test_char();
    test_string();
    test_mbstring();
    test_float();
    test_ucn();
    test_compound();
}
