// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/gcc_gfc-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -Wformat; exercises the __gcc_gfc__ format
// c-note: (the gfortran warning callable), valid C90/C99 specifiers,
// c-note: the %C/%L gfc extensions, and the warned-about bad forms.
// c-note: SafeC has no GCC attributes and no format checking, so
// c-note: the attribute is dropped, gfc_warn becomes a bodiless
// c-note: variadic extern "C" fn, and every call is kept, the
// c-note: warned-about forms type-checking as written. #include
// c-note: "format.h" is resolved by hand: llong/ullong are
// c-longlong spellings, ssize_t is isize, unsigned_ptrdiff_t is
// c-note: usize, locus is a named empty struct (typedef struct
// c-note: locus locus) with locus * as ptr locus, and "%s" given &i
// c-note: becomes (&i) as ptr i32. main is added (compile-only C
// c-note: file, no main).
extern "C" {
    fn gfc_warn(fmt: ptr const c_char, ...) -> c_int;
}
type llong = c_longlong;
type ullong = c_ulonglong;
struct locus {
    x: i32,
}
fn foo(u: c_uint, i: i32, s: ptr c_char, ul: c_ulong, l: c_long, ll: c_longlong, ull: c_ulonglong, loc: ptr locus, sz: usize, pd: isize, ssz: isize, upd: usize) -> void {
    var r0: c_int = gfc_warn("%%");
    var r1: c_int = gfc_warn("%u%d%i%c%s%%", u, i, i, i, s);
    var r2: c_int = gfc_warn("%lu%ld%li%%", ul, l, l);
    var r3: c_int = gfc_warn("%llu%lld%lli%%", ull, ll, ll);
    var r4: c_int = gfc_warn("%zu%zd%zi%%", sz, ssz, ssz);
    var r5: c_int = gfc_warn("%tu%td%ti%%", upd, pd, pd);
    var r6: c_int = gfc_warn("%C");
    var r7: c_int = gfc_warn("%L", loc);
    var r8: c_int = gfc_warn("%d", l);
    var r9: c_int = gfc_warn("%d", ll);
    var r10: c_int = gfc_warn("%s", (&i) as ptr i32);
    var r11: c_int = gfc_warn("%L", (&i) as ptr i32);
    var r12: c_int = gfc_warn("%C", i);
    return;
}
fn main() -> i32 {
    return 0;
}
