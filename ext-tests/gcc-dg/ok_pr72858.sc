// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/pr72858.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -Wformat diagnostic-suggestion test; every mismatched sprintf call kept verbatim (checker does not format-check variadics). #include "format.h" resolved by hand: sprintf declared extern below. long double has no SafeC spelling, so ldexpr params use an opaque LongDouble type (only ever passed through to sprintf). struct s local passed to sprintf kept verbatim. All format literals bound in a str var and passed via raw_ptr(f) as ptr const c_char. main added (compile-only file).
extern "C" {
    type LongDouble;
    fn sprintf(s: ptr c_char, fmt: ptr const c_char, ...) -> c_int;
}
struct S {
    i: i32
}
fn test_x(d: ptr c_char, iexpr: i32, uiexpr: c_uint, lexpr: c_long, ulexpr: c_ulong, llexpr: c_longlong, ullexpr: c_ulonglong, fexpr: f32, dexpr: f64, ldexpr: LongDouble, ptr: ptr void) -> void {
    var f: str = " %-8x ";
    sprintf(d, raw_ptr(f) as ptr const c_char, iexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, uiexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, lexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, ulexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, llexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, ullexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, fexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, dexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, ldexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, ptr);
    var s: S = S { i: 0 };
    sprintf(d, raw_ptr(f) as ptr const c_char, s);
}
fn test_lx(d: ptr c_char, iexpr: i32, uiexpr: c_uint, lexpr: c_long, ulexpr: c_ulong, llexpr: c_longlong, ullexpr: c_ulonglong, fexpr: f32, dexpr: f64, ldexpr: LongDouble) -> void {
    var f: str = " %-8lx ";
    sprintf(d, raw_ptr(f) as ptr const c_char, iexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, uiexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, lexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, ulexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, llexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, ullexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, fexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, dexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, ldexpr);
}
fn test_o(d: ptr c_char, iexpr: i32, uiexpr: c_uint, lexpr: c_long, ulexpr: c_ulong, llexpr: c_longlong, ullexpr: c_ulonglong) -> void {
    var f: str = " %-8o ";
    sprintf(d, raw_ptr(f) as ptr const c_char, iexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, uiexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, lexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, ulexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, llexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, ullexpr);
}
fn test_lo(d: ptr c_char, iexpr: i32, uiexpr: c_uint, lexpr: c_long, ulexpr: c_ulong, llexpr: c_longlong, ullexpr: c_ulonglong) -> void {
    var f: str = " %-8lo ";
    sprintf(d, raw_ptr(f) as ptr const c_char, iexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, uiexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, lexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, ulexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, llexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, ullexpr);
}
fn test_e(d: ptr c_char, iexpr: i32, fexpr: f32, dexpr: f64, ldexpr: LongDouble) -> void {
    var f: str = " %-8e ";
    sprintf(d, raw_ptr(f) as ptr const c_char, iexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, fexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, dexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, ldexpr);
}
fn test_Le(d: ptr c_char, iexpr: i32, fexpr: f32, dexpr: f64, ldexpr: LongDouble) -> void {
    var f: str = " %-8Le ";
    sprintf(d, raw_ptr(f) as ptr const c_char, iexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, fexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, dexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, ldexpr);
}
fn test_E(d: ptr c_char, iexpr: i32, fexpr: f32, dexpr: f64, ldexpr: LongDouble) -> void {
    var f: str = " %-8E ";
    sprintf(d, raw_ptr(f) as ptr const c_char, iexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, fexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, dexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, ldexpr);
}
fn test_LE(d: ptr c_char, iexpr: i32, fexpr: f32, dexpr: f64, ldexpr: LongDouble) -> void {
    var f: str = " %-8LE ";
    sprintf(d, raw_ptr(f) as ptr const c_char, iexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, fexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, dexpr);
    sprintf(d, raw_ptr(f) as ptr const c_char, ldexpr);
}
fn test_everything(d: ptr c_char, lexpr: c_long) -> void {
    var f: str = "before %-+*.*lld after";
    sprintf(d, raw_ptr(f) as ptr const c_char, lexpr, lexpr, lexpr);
}
fn main() -> i32 {
    return 0;
}
