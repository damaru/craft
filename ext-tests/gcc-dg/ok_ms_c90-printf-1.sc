// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c90-printf-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat; the MS
// c-note: twin of ok_c90-printf-1.sc: checks C90 printf format
// c-note: handling (width/precision/flags, %h/%l/%L, %n with width/
// c-note: const/NULL, bad argument types, wrong counts, embedded
// c-note: NULs, a NULL format and a trailing bare %). SafeC has no
// c-note: format checking and no preprocessor, so the #include
// c-note: "format.h" is hand-resolved (only printf is used): llong/
// c-note: ullong become c_longlong/c_ulonglong, wint_t c_uint,
// c-note: wchar_t * ptr c_uint, long double f64, signed/unsigned
// c-char * ptr c_schar/ptr c_uchar, and foo itself passed to %p
// c-note: stays foo. printf is declared variadic; format literals
// c-note: stay inline except embedded-NUL formats which go through
// c-note: str vars + raw_ptr.
// c-note: NULL becomes a null-initialised ptr const c_char var
// c-note: (a bare null argument aborts the checker, E399), (int *)0/
// c-note: (char *)0 become typed null ptr vars, and the wide L"foo"
// c-note: cast becomes a c_uint array via raw_ptr as ptr const
// c_char. The checker does not validate format strings.
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
type llong = c_longlong;
type ullong = c_ulonglong;
var wide: [4]c_uint = [102, 111, 111, ..];
var nullfmt: ptr const c_char = null;
var nulln: ptr i32 = null;
var nulls: ptr c_char = null;
fn foo(i: i32, i1: i32, i2: i32, u: c_uint, d: f64, s: ptr c_char, p: ptr void, n: ptr i32, hn: ptr c_short, l: c_long, ul: c_ulong, ln: ptr c_long, ld: f64, lc: c_uint, ls: ptr c_uint, ll: llong, ull: ullong, un: ptr c_uint, cn: ptr const i32, ss: ptr c_schar, us: ptr c_uchar, css: ptr const c_schar, u1: c_uint, u2: c_uint) -> void {
    var f0: str = "\0";
    var f1: str = "%d\0";
    var f2: str = "%d\0%d";
    var r0: c_int = printf("%d\n", i);
    var r1: c_int = printf("%+d\n", i);
    var r2: c_int = printf("%3d\n", i);
    var r3: c_int = printf("%-3d\n", i);
    var r4: c_int = printf("%*d\n", i1, i);
    var r5: c_int = printf("%d %lu\n", i, ul);
    var r6: c_int = printf("%5n\n", n);
    var r7: c_int = printf("%%");
    var r8: c_int = printf("%-%");
    var r9: c_int = printf("%-%\n");
    var r10: c_int = printf("%5%\n");
    var r11: c_int = printf("%h%\n");
    var r12: c_int = printf("%hd", i);
    var r13: c_int = printf("%hi", i);
    var r14: c_int = printf("%ho%hu%hx%hX", u, u, u, u);
    var r15: c_int = printf("%hn", hn);
    var r16: c_int = printf("%hf", d);
    var r17: c_int = printf("%he", d);
    var r18: c_int = printf("%hE", d);
    var r19: c_int = printf("%hg", d);
    var r20: c_int = printf("%hG", d);
    var r21: c_int = printf("%hc", i);
    var r22: c_int = printf("%hs", hn);
    var r23: c_int = printf("%hp", p);
    var r24: c_int = printf("%h");
    var r25: c_int = printf("%ld%li%lo%lu%lx%lX", l, l, ul, ul, ul, ul);
    var r26: c_int = printf("%ln", ln);
    var r27: c_int = printf("%lf", d);
    var r28: c_int = printf("%le", d);
    var r29: c_int = printf("%lE", d);
    var r30: c_int = printf("%lg", d);
    var r31: c_int = printf("%lG", d);
    var r32: c_int = printf("%lp", p);
    var r33: c_int = printf("%lc", lc);
    var r34: c_int = printf("%ls", ls);
    var r35: c_int = printf("%d%i%o%u%x%X%f%e%E%g%G%c%s%p%n%%", i, i, u, u, u, u, d, d, d, d, d, i, s, p, n);
    var r36: c_int = printf("%-d%-i%-o%-u%-x%-X%-f%-e%-E%-g%-G%-c%-s%-p", i, i, u, u, u, u, d, d, d, d, d, i, s, p);
    var r37: c_int = printf("%-n", n);
    var r38: c_int = printf("%+d%+i%+f%+e%+E%+g%+G\n", i, i, d, d, d, d, d);
    var r39: c_int = printf("%+o", u);
    var r40: c_int = printf("%+u", u);
    var r41: c_int = printf("%+x", u);
    var r42: c_int = printf("%+X", u);
    var r43: c_int = printf("%+c", i);
    var r44: c_int = printf("%+s", s);
    var r45: c_int = printf("%+p", p);
    var r46: c_int = printf("%+n", n);
    var r47: c_int = printf("% +d", i);
    var r48: c_int = printf("%+ d", i);
    var r49: c_int = printf("% d% i% f% e% E% g% G\n", i, i, d, d, d, d, d);
    var r50: c_int = printf("% o", u);
    var r51: c_int = printf("% u", u);
    var r52: c_int = printf("% x", u);
    var r53: c_int = printf("% X", u);
    var r54: c_int = printf("% c", i);
    var r55: c_int = printf("% s", s);
    var r56: c_int = printf("% p", p);
    var r57: c_int = printf("% n", n);
    var r58: c_int = printf("%#o%#x%#X%#e%#E%#f%#g%#G", u, u, u, d, d, d, d, d);
    var r59: c_int = printf("%#d", i);
    var r60: c_int = printf("%#i", i);
    var r61: c_int = printf("%#u", u);
    var r62: c_int = printf("%#c", i);
    var r63: c_int = printf("%#s", s);
    var r64: c_int = printf("%#p", p);
    var r65: c_int = printf("%#n", n);
    var r66: c_int = printf("%08d%08i%08o%08u%08x%08X%08e%08E%08f%08g%08G", i, i, u, u, u, u, d, d, d, d, d);
    var r67: c_int = printf("%0c", i);
    var r68: c_int = printf("%0s", s);
    var r69: c_int = printf("%0p", p);
    var r70: c_int = printf("%0n", n);
    var r71: c_int = printf("%-08d", i);
    var r72: c_int = printf("%-08i", i);
    var r73: c_int = printf("%-08o", u);
    var r74: c_int = printf("%-08u", u);
    var r75: c_int = printf("%-08x", u);
    var r76: c_int = printf("%-08X", u);
    var r77: c_int = printf("%-08e", d);
    var r78: c_int = printf("%-08E", d);
    var r79: c_int = printf("%-08f", d);
    var r80: c_int = printf("%-08g", d);
    var r81: c_int = printf("%-08G", d);
    var r82: c_int = printf("%d", l);
    var r83: c_int = printf("%ld", i);
    var r84: c_int = printf("%s", n);
    var r85: c_int = printf("%p", i);
    var r86: c_int = printf("%n", p);
    var r87: c_int = printf("%p", foo);
    var r88: c_int = printf("%n", un);
    var r89: c_int = printf("%p", n);
    var r90: c_int = printf("%p%p%p%p", s, ss, us, css);
    var r91: c_int = printf("%s%s%s%s", s, ss, us, css);
    var r92: c_int = printf("%s", p);
    var r93: c_int = printf("%d", u);
    var r94: c_int = printf("%d%d", i);
    var r95: c_int = printf("%d", i, i);
    var r96: c_int = printf("");
    var r97: c_int = printf(raw_ptr(f0) as ptr const c_char);
    var r98: c_int = printf(raw_ptr(f1) as ptr const c_char, i);
    var r99: c_int = printf(raw_ptr(f2) as ptr const c_char, i, i);
    var r100: c_int = printf(nullfmt);
    var r101: c_int = printf("%");
    var r102: c_int = printf("%++d", i);
    var r103: c_int = printf("%n", cn);
    var r104: c_int = printf(raw_ptr(wide) as ptr const c_char);
    var r105: c_int = printf("%n", nulln);
    var r106: c_int = printf("%s", nulls);
    return;
}
fn main() -> i32 {
    return 0;
}
