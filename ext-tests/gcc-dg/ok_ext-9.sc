// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ext-9.c
// tags: portable needs-cpp needs-libc c23
// c-note: dg-do compile -std=gnu23 -Wformat; the test checks the
// c-note: deprecated %q/%L/%Z length modifiers with the C23 %b/%B
// c-note: conversions. SafeC has no format checking, so the forms
// c-note: type-check as written. #include "format.h" resolved by hand:
// c-note: u_quad_t becomes c_ulonglong; uintmax_t/unsigned_ptrdiff_t
// c-note: have no SafeC primitive so uj is c_ulonglong and ut is usize
// c-note: (ok_c23-printf-1.sc); the int_leastN_t/uint_leastN_t/
// c-note: int_fastN_t/uint_fastN_t parameters take their x86-64 widths.
// c-note: Parameters named i32/u32 &c. are suffixed v (bare i32 is a
// c-note: type name, E308). Only uq/ull/z are used in the body, as in C.
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(uq: c_ulonglong, u: c_uint, us: c_ushort, uc: c_uchar, ul: c_ulong, ull: c_ulonglong, uj: c_ulonglong, z: usize, ut: usize, i8v: c_schar, i16v: c_short, i32v: i32, i64v: c_longlong, u8v: c_uchar, u16v: c_ushort, u32v: c_uint, u64v: c_ulonglong, if8v: c_char, if16v: c_long, if32v: c_long, if64v: c_longlong, uf8v: c_uchar, uf16v: c_ulong, uf32v: c_ulong, uf64v: c_ulonglong) -> void {
    var r0: c_int = printf("%qb%qB", uq, uq);
    var r1: c_int = printf("%Lb%LB", ull, ull);
    var r2: c_int = printf("%Zb%ZB", z, z);
    return;
}
fn main() -> i32 {
    return 0;
}
