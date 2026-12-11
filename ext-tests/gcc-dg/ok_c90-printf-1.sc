// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c90-printf-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat; the test
// c-note: checks C90 printf format handling: width/precision/flags, %h/%l/%L
// c-note: length modifiers (the %L long-double and C99-long-long forms),
// c-note: %n with width/const/NULL, bad argument types, wrong argument
// c-note: counts, embedded NULs, a NULL format and a trailing bare %.
// c-note: SafeC has no format checking and no preprocessor, so
// c-note: #include "format.h" is resolved by hand (only printf is used):
// c-note: llong/ullong become c_longlong/c_ulonglong type aliases, wint_t
// c-note: becomes c_uint and wchar_t * becomes ptr c_uint (the 32-bit wide
// c-note: spellings of c-tests/ok_00220.sc), long double has no SafeC
// c-note: spelling and becomes f64 (ok_00204.sc), signed char*/unsigned
// c-note: char* become ptr c_schar/ptr c_uchar, and foo itself passed to
// c-note: %p stays foo. printf is declared variadic in extern "C"; format
// c-note: literals stay inline as in ok_asm_fprintf-1.sc, except
// c-note: embedded-NUL formats which go through str vars (+ raw_ptr),
// c-note: and the two trailing-%5n formats, whose \a (bell, 7) escape has
// c-note: no SafeC string spelling (\u{...} is char-literal only), which
// c-note: go through [N]c_char arrays spelled byte for byte,
// c-note: NULL becomes a null-initialised ptr const c_char var (a bare
// c-note: null argument aborts the checker, E399), (int *)0 / (char *)0
// c-note: become typed null ptr vars, and the wide L"foo" cast becomes a
// c-note: c_uint array passed via raw_ptr as ptr const c_char. The
// c-note: checker does not validate format strings against variadic
// c-note: arguments, so the warned-about forms type-check as written.
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
type llong = c_longlong;
type ullong = c_ulonglong;
var wide: [4]c_uint = [102, 111, 111, ..];
var nullfmt: ptr const c_char = null;
var nulln: ptr i32 = null;
var nulls: ptr c_char = null;
    var f131: str = "\0";
    var f132: str = "%d\0";
    var f133: str = "%d\0%d";
fn foo(i: i32, i1: i32, i2: i32, u: c_uint, d: f64, s: ptr c_char, p: ptr void, n: ptr i32, hn: ptr c_short, l: c_long, ul: c_ulong, ln: ptr c_long, ld: f64, lc: c_uint, ls: ptr c_uint, ll: llong, ull: ullong, un: ptr c_uint, cn: ptr const i32, ss: ptr c_schar, us: ptr c_uchar, css: ptr const c_schar, u1: c_uint, u2: c_uint) -> void {
    var r0: c_int = printf("%d\n", i);
    var r1: c_int = printf("%+d\n", i);
    var r2: c_int = printf("%3d\n", i);
    var r3: c_int = printf("%-3d\n", i);
    var r4: c_int = printf("%.7d\n", i);
    var r5: c_int = printf("%+9.4d\n", i);
    var r6: c_int = printf("%.3ld\n", l);
    var r7: c_int = printf("%*d\n", i1, i);
    var r8: c_int = printf("%.*d\n", i2, i);
    var r9: c_int = printf("%*.*ld\n", i1, i2, l);
    var r10: c_int = printf("%d %lu\n", i, ul);
    var r11: c_int = printf("%.e\n", d);
    var r12: c_int = printf("%5n\n", n);
    var r13: c_int = printf("%.-5d\n", i);
    var r14: c_int = printf("%.-*d\n", i);
    var r15: c_int = printf("%.3c\n", i);
    var r16: c_int = printf("%.3p\n", p);
    var r17: c_int = printf("%.3n\n", n);
    var r18: c_int = printf("%%");
    var r19: c_int = printf("%.3%");
    var r20: c_int = printf("%-%");
    var r21: c_int = printf("%-%\n");
    var r22: c_int = printf("%5%\n");
    var r23: c_int = printf("%h%\n");
    var r24: c_int = printf("%hd", i);
    var r25: c_int = printf("%hi", i);
    var r26: c_int = printf("%ho%hu%hx%hX", u, u, u, u);
    var r27: c_int = printf("%hn", hn);
    var r28: c_int = printf(" %hf", d);
    var r29: c_int = printf(" %he", d);
    var r30: c_int = printf(" %hE", d);
    var r31: c_int = printf(" %hg", d);
    var r32: c_int = printf(" %hG", d);
    var r33: c_int = printf(" %hc", i);
    var r34: c_int = printf(" %hs", s);
    var r35: c_int = printf(" %hp", p);
    var r36: c_int = printf(" %h");
    var r37: c_int = printf(" %h.");
    var r38: c_int = printf(" %ld%li%lo%lu%lx%lX", l, l, ul, ul, ul, ul);
    var r39: c_int = printf(" %ln", ln);
    var r40: c_int = printf(" %lf", d);
    var r41: c_int = printf(" %le", d);
    var r42: c_int = printf(" %lE", d);
    var r43: c_int = printf(" %lg", d);
    var r44: c_int = printf(" %lG", d);
    var r45: c_int = printf(" %lp", p);
    var r46: c_int = printf("%lc", lc);
    var r47: c_int = printf("%ls", ls);
    var r48: c_int = printf("%Le%LE%Lf%Lg%LG", ld, ld, ld, ld, ld);
    var r49: c_int = printf("%Ld", ll);
    var r50: c_int = printf("%Li", ll);
    var r51: c_int = printf("%Lo", ull);
    var r52: c_int = printf("%Lu", ull);
    var r53: c_int = printf("%Lx", ull);
    var r54: c_int = printf("%LX", ull);
    var r55: c_int = printf("%Lc", i);
    var r56: c_int = printf("%Ls", s);
    var r57: c_int = printf("%Lp", p);
    var r58: c_int = printf("%Ln", n);
    var r59: c_int = printf("%d%i%o%u%x%X%f%e%E%g%G%c%s%p%n%%", i, i, u, u, u, u, d, d, d, d, d, i, s, p, n);
    var r60: c_int = printf("%-d%-i%-o%-u%-x%-X%-f%-e%-E%-g%-G%-c%-s%-p", i, i, u, u, u, u, d, d, d, d, d, i, s, p);
    var r61: c_int = printf("%-n", n);
    var r62: c_int = printf("%+d%+i%+f%+e%+E%+g%+G\n", i, i, d, d, d, d, d);
    var r63: c_int = printf("%+o", u);
    var r64: c_int = printf("%+u", u);
    var r65: c_int = printf("%+x", u);
    var r66: c_int = printf("%+X", u);
    var r67: c_int = printf("%+c", i);
    var r68: c_int = printf("%+s", s);
    var r69: c_int = printf("%+p", p);
    var r70: c_int = printf("%+n", n);
    var r71: c_int = printf("% +d", i);
    var r72: c_int = printf("%+ d", i);
    var r73: c_int = printf("% d% i% f% e% E% g% G\n", i, i, d, d, d, d, d);
    var r74: c_int = printf("% o", u);
    var r75: c_int = printf("% u", u);
    var r76: c_int = printf("% x", u);
    var r77: c_int = printf("% X", u);
    var r78: c_int = printf("% c", i);
    var r79: c_int = printf("% s", s);
    var r80: c_int = printf("% p", p);
    var r81: c_int = printf("% n", n);
    var r82: c_int = printf("%#o%#x%#X%#e%#E%#f%#g%#G", u, u, u, d, d, d, d, d);
    var r83: c_int = printf("%#d", i);
    var r84: c_int = printf("%#i", i);
    var r85: c_int = printf("%#u", u);
    var r86: c_int = printf("%#c", i);
    var r87: c_int = printf("%#s", s);
    var r88: c_int = printf("%#p", p);
    var r89: c_int = printf("%#n", n);
    var r90: c_int = printf("%08d%08i%08o%08u%08x%08X%08e%08E%08f%08g%08G", i, i, u, u, u, u, d, d, d, d, d);
    var r91: c_int = printf("%0c", i);
    var r92: c_int = printf("%0s", s);
    var r93: c_int = printf("%0p", p);
    var r94: c_int = printf("%0n", n);
    var r95: c_int = printf("%08.5d", i);
    var r96: c_int = printf("%08.5i", i);
    var r97: c_int = printf("%08.5o", u);
    var r98: c_int = printf("%08.5u", u);
    var r99: c_int = printf("%08.5x", u);
    var r100: c_int = printf("%08.5X", u);
    var r101: c_int = printf("%08.5f%08.5e%08.5E%08.5g%08.5G", d, d, d, d, d);
    var r102: c_int = printf("%-08d", i);
    var r103: c_int = printf("%-08i", i);
    var r104: c_int = printf("%-08o", u);
    var r105: c_int = printf("%-08u", u);
    var r106: c_int = printf("%-08x", u);
    var r107: c_int = printf("%-08X", u);
    var r108: c_int = printf("%-08e", d);
    var r109: c_int = printf("%-08E", d);
    var r110: c_int = printf("%-08f", d);
    var r111: c_int = printf("%-08g", d);
    var r112: c_int = printf("%-08G", d);
    var r113: c_int = printf("%d", l);
    var r114: c_int = printf("%*.*d", l, i2, i);
    var r115: c_int = printf("%*.*d", i1, l, i);
    var r116: c_int = printf("%ld", i);
    var r117: c_int = printf("%s", n);
    var r118: c_int = printf("%p", i);
    var r119: c_int = printf("%n", p);
    var r120: c_int = printf("%p", foo);
    var r121: c_int = printf("%n", un);
    var r122: c_int = printf("%p", n);
    var r123: c_int = printf("%p%p%p%p", s, ss, us, css);
    var r124: c_int = printf("%s%s%s%s", s, ss, us, css);
    var r125: c_int = printf("%s", p);
    var r126: c_int = printf("%d", u);
    var r127: c_int = printf("%*.*d", u1, u2, i);
    var r128: c_int = printf("%d%d", i);
    var r129: c_int = printf("%d", i, i);
    var r130: c_int = printf("");
    var r131: c_int = printf(raw_ptr(f131) as ptr const c_char);
    var r132: c_int = printf(raw_ptr(f132) as ptr const c_char, i);
    var r133: c_int = printf(raw_ptr(f133) as ptr const c_char, i, i);
    var r134: c_int = printf(nullfmt);
    var r135: c_int = printf("%");
    var r136: c_int = printf("%++d", i);
    var r137: c_int = printf("%n", cn);
    var r138: c_int = printf(raw_ptr(wide) as ptr const c_char);
    var r139: c_int = printf("%n", nulln);
    var r140: c_int = printf("%s", nulls);
    var f141: [11]c_char = [92, 7, 10, 32, 34, 9, 37, 53, 110, 10, ..];
    var r141: c_int = printf(raw_ptr(f141) as ptr const c_char, n);
    var f142: [9]c_char = [92, 97, 92, 110, 37, 53, 110, 10, ..];
    var r142: c_int = printf(raw_ptr(f142) as ptr const c_char, n);
    return;
}
fn main() -> i32 {
    return 0;
}
