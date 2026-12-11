// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c99-printf-1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile on *-*-mingw* -std=iso9899:1999 -pedantic
// c-note: -Wformat; C99 %h/%l length-modifier constructions (valid and
// c-note: invalid), every bare conversion, and the -/space/+/#/0 flags
// c-note: against each conversion, plus %hhn pointer-sign checks.
// c-note: SafeC has no format checking and no preprocessor, so
// c-note: #include "format.h" (USE_SYSTEM_FORMATS) is resolved by hand
// c-note: (only printf used): wint_t is c_uint, wchar_t is c_int (the
// c-note: 32-bit wide spellings of ok_c99-printf-1.sc),
// c-note: intmax_t/uintmax_t become c_longlong/c_ulonglong, signed_size_t/
// c-note: ptrdiff_t become isize, signed char */unsigned char * become
// c-note: ptr c_schar/ptr c_uchar, long double becomes f64, and the
// c-note: (short *) cast on %hs becomes an `as` cast to ptr c_short.
// c-note: The checker does not validate format strings against variadic
// c-note: arguments, so the warned-about forms type-check as written.
// c-note: main is added (compile-only C file, no main).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(i: i32, u: c_uint, d: f64, s: ptr c_char, p: ptr void, n: ptr i32, ld: f64, lc: c_uint, ls: ptr c_int, ll: c_longlong, ull: c_ulonglong, ss: ptr c_schar, us: ptr c_uchar, lln: ptr c_longlong, j: c_longlong, uj: c_ulonglong, jn: ptr c_longlong, z: usize, sz: isize, zn: ptr isize, t: isize, tn: ptr isize) -> void {
    var r0: c_int = printf("%hf", d);
    var r1: c_int = printf("%hF", d);
    var r2: c_int = printf("%he", d);
    var r3: c_int = printf("%hE", d);
    var r4: c_int = printf("%hg", d);
    var r5: c_int = printf("%hG", d);
    var r6: c_int = printf("%ha", d);
    var r7: c_int = printf("%hA", d);
    var r8: c_int = printf("%hc", i);
    var r9: c_int = printf("%hs", s as ptr c_short);
    var r10: c_int = printf("%hp", p);
    var r11: c_int = printf("%lc", lc);
    var r12: c_int = printf("%ls", ls);
    var r13: c_int = printf("%lp", p);
    var r14: c_int = printf("%d%i%o%u%x%X%f%e%E%g%G%c%s%p%n%%", i, i, u, u, u, u, d, d, d, d, d, i, s, p, n);
    var r15: c_int = printf("%-d%-i%-o%-u%-x%-X%-f%-e%-E%-g%-G%-c%-s%-p", i, i, u, u, u, u, d, d, d, d, d, i, s, p);
    var r16: c_int = printf("%-n", n);
    var r17: c_int = printf("%+d%+i%+f%+e%+E%+g%+G\n", i, i, d, d, d, d, d);
    var r18: c_int = printf("%+o", u);
    var r19: c_int = printf("%+u", u);
    var r20: c_int = printf("%+x", u);
    var r21: c_int = printf("%+X", u);
    var r22: c_int = printf("%+c", i);
    var r23: c_int = printf("%+s", s);
    var r24: c_int = printf("%+p", p);
    var r25: c_int = printf("%+n", n);
    var r26: c_int = printf("% +d", i);
    var r27: c_int = printf("%+ d", i);
    var r28: c_int = printf("% d% i% f% e% E% g% G\n", i, i, d, d, d, d, d);
    var r29: c_int = printf("% o", u);
    var r30: c_int = printf("% u", u);
    var r31: c_int = printf("% x", u);
    var r32: c_int = printf("% X", u);
    var r33: c_int = printf("% c", i);
    var r34: c_int = printf("% s", s);
    var r35: c_int = printf("% p", p);
    var r36: c_int = printf("% n", n);
    var r37: c_int = printf("%#o%#x%#X%#e%#E%#f%#g%#G", u, u, u, d, d, d, d, d);
    var r38: c_int = printf("%#d", i);
    var r39: c_int = printf("%#i", i);
    var r40: c_int = printf("%#u", u);
    var r41: c_int = printf("%#c", i);
    var r42: c_int = printf("%#s", s);
    var r43: c_int = printf("%#p", p);
    var r44: c_int = printf("%#n", n);
    var r45: c_int = printf("%08d%08i%08o%08u%08x%08X%08e%08E%08f%08g%08G", i, i, u, u, u, u, d, d, d, d, d);
    var r46: c_int = printf("%0c", i);
    var r47: c_int = printf("%0s", s);
    var r48: c_int = printf("%0p", p);
    var r49: c_int = printf("%0n", n);
    var r50: c_int = printf("%-08d", i);
    var r51: c_int = printf("%-08i", i);
    var r52: c_int = printf("%-08o", u);
    var r53: c_int = printf("%-08u", u);
    var r54: c_int = printf("%-08x", u);
    var r55: c_int = printf("%-08X", u);
    var r56: c_int = printf("%-08e", d);
    var r57: c_int = printf("%-08E", d);
    var r58: c_int = printf("%-08f", d);
    var r59: c_int = printf("%-08F", d);
    var r60: c_int = printf("%-08g", d);
    var r61: c_int = printf("%-08G", d);
    var r62: c_int = printf("%-08a", d);
    var r63: c_int = printf("%-08A", d);
    var r64: c_int = printf("%hhn", s);
    var r65: c_int = printf("%hhn", us);
    return;
}
fn main() -> i32 {
    return 0;
}
