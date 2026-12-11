// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c2y-delimited-escape-seq-4.c
// tags: portable needs-cpp needs-libc
// c-note: N3353 delimited escapes are C2y-only, so under -Wc23-c2y-compat
// each use draws a dg-warning; the #if guard #errors if any delimited form
// differs from its plain spelling. SafeC has no wide/char16/char32 literals
// and no \u escapes, so each escape is resolved by hand to its code point:
// char32/16/wchar arrays become [N]i32, char arrays become [N]c_char.
// __builtin_abort becomes abort. (j is absent in the C source, as there.)
extern "C" {
    fn abort() -> void;
}
var a: [4]i32 = [0x1234, 0x10FFFD, 0x1234, 0x10FFFD];
var b: [3]i32 = [0x1234, 0x10FFFD, 0x1234];
var c: [3]i32 = [0x29C, 0x10FFFD, 0x29C];
var d: [3]i32 = [0x1234, 0xBFFD, 0x1234];
var e: [3]i32 = [0x1234, 0xBFFD, 0x1234];
var f: [3]i32 = [0x29C, 0xBFFD, 0x29C];
var g: [3]i32 = [0x1234, 0xBFFD, 0x1234];
var h: [3]i32 = [0x1234, 0xBFFD, 0x1234];
var i: [3]i32 = [0x29C, 0xBFFD, 0x29C];
var k: [2]c_char = [0x34, 0x3D];
var l: [2]c_char = [0x1C, 0x7E];
fn main() -> i32 {
    if (a[0] != 0x1234 || a[1] != 0x10FFFD || a[2] != a[0] || a[3] != a[1] || b[0] != 0x1234 || b[1] != 0x10FFFD || b[2] != b[0] || c[0] != 0x29C || c[1] != 0x10FFFD || c[2] != c[1]) { abort(); }
    if (d[0] != 0x1234 || d[1] != 0xBFFD || d[2] != d[0] || e[0] != 0x1234 || e[1] != 0xBFFD || e[2] != e[0] || f[0] != 0x29C || f[1] != 0xBFFD || f[2] != f[1]) { abort(); }
    if (g[0] != 0x1234 || g[1] != 0xBFFD || g[2] != g[0] || h[0] != 0x1234 || h[1] != 0xBFFD || h[2] != h[0] || i[0] != 0x29C || i[1] != 0xBFFD || i[2] != i[1]) { abort(); }
    if ((k[0] as i32) != 0x34 || (k[1] as i32) != 0x3D || (l[0] as i32) != 0x1C || (l[1] as i32) != 0x7E) { abort(); }
    return 0;
}
