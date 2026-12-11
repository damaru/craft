// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c99-printf-1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=iso9899:1999 -pedantic -Wformat; the test
// c-note: checks the C99 %h/%hh/%l/%ll/%j/%z/%t/%L length-modifier
// c-note: constructions (valid and invalid), every bare conversion,
// c-note: and the -/space/+/#/0 flags against each conversion. SafeC
// c-note: has no format checking and no preprocessor, so
// c-note: #include "format.h" is resolved by hand (only printf is
// c-note: used): wint_t is c_uint, wchar_t is c_int (the 32-bit wide
// c-note: spellings of c-tests/ok_00220.sc), intmax_t/uintmax_t have no
// c-note: SafeC primitive so they become c_longlong/c_ulonglong (the
// c-note: spellings of ok_c23-printf-1.sc), signed_size_t/ptrdiff_t
// c-note: become isize, signed char */unsigned char * become
// c-note: ptr c_schar/ptr c_uchar, and long double has no SafeC
// c-note: spelling so it becomes f64 (ok_00204.sc). The checker does
// c-note: not validate format strings against variadic arguments, so
// c-note: the warned-about forms type-check as written. main is added
// c-note: (compile-only C file, no main).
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
    var r9: c_int = printf("%hs", s);
    var r10: c_int = printf("%hp", p);
    var r11: c_int = printf("%hhd%hhi%hho%hhu%hhx%hhX", i, i, u, u, u, u);
    var r12: c_int = printf("%hhn", ss);
    var r13: c_int = printf("%hhf", d);
    var r14: c_int = printf("%hhF", d);
    var r15: c_int = printf("%hhe", d);
    var r16: c_int = printf("%hhE", d);
    var r17: c_int = printf("%hhg", d);
    var r18: c_int = printf("%hhG", d);
    var r19: c_int = printf("%hha", d);
    var r20: c_int = printf("%hhA", d);
    var r21: c_int = printf("%hhc", i);
    var r22: c_int = printf("%hhs", s);
    var r23: c_int = printf("%hhp", p);
    var r24: c_int = printf("%lc", lc);
    var r25: c_int = printf("%ls", ls);
    var r26: c_int = printf("%lf%lF%le%lE%lg%lG%la%lA", d, d, d, d, d, d, d, d);
    var r27: c_int = printf("%lp", p);
    var r28: c_int = printf("%lld%lli%llo%llu%llx%llX", ll, ll, ull, ull, ull, ull);
    var r29: c_int = printf("%lln", lln);
    var r30: c_int = printf("%llf", d);
    var r31: c_int = printf("%llF", d);
    var r32: c_int = printf("%lle", d);
    var r33: c_int = printf("%llE", d);
    var r34: c_int = printf("%llg", d);
    var r35: c_int = printf("%llG", d);
    var r36: c_int = printf("%lla", d);
    var r37: c_int = printf("%llA", d);
    var r38: c_int = printf("%llc", i);
    var r39: c_int = printf("%lls", s);
    var r40: c_int = printf("%llp", p);
    var r41: c_int = printf("%jd%ji%jo%ju%jx%jX", j, j, uj, uj, uj, uj);
    var r42: c_int = printf("%jn", jn);
    var r43: c_int = printf("%jf", d);
    var r44: c_int = printf("%jF", d);
    var r45: c_int = printf("%je", d);
    var r46: c_int = printf("%jE", d);
    var r47: c_int = printf("%jg", d);
    var r48: c_int = printf("%jG", d);
    var r49: c_int = printf("%ja", d);
    var r50: c_int = printf("%jA", d);
    var r51: c_int = printf("%jc", i);
    var r52: c_int = printf("%js", s);
    var r53: c_int = printf("%jp", p);
    var r54: c_int = printf("%zd%zi%zo%zu%zx%zX", sz, sz, z, z, z, z);
    var r55: c_int = printf("%zn", zn);
    var r56: c_int = printf("%zf", d);
    var r57: c_int = printf("%zF", d);
    var r58: c_int = printf("%ze", d);
    var r59: c_int = printf("%zE", d);
    var r60: c_int = printf("%zg", d);
    var r61: c_int = printf("%zG", d);
    var r62: c_int = printf("%za", d);
    var r63: c_int = printf("%zA", d);
    var r64: c_int = printf("%zc", i);
    var r65: c_int = printf("%zs", s);
    var r66: c_int = printf("%zp", p);
    var r67: c_int = printf("%td%ti%to%tu%tx%tX", t, t, t, t, t, t);
    var r68: c_int = printf("%tn", tn);
    var r69: c_int = printf("%tf", d);
    var r70: c_int = printf("%tF", d);
    var r71: c_int = printf("%te", d);
    var r72: c_int = printf("%tE", d);
    var r73: c_int = printf("%tg", d);
    var r74: c_int = printf("%tG", d);
    var r75: c_int = printf("%ta", d);
    var r76: c_int = printf("%tA", d);
    var r77: c_int = printf("%tc", i);
    var r78: c_int = printf("%ts", s);
    var r79: c_int = printf("%tp", p);
    var r80: c_int = printf("%Le%LE%Lf%LF%Lg%LG%La%LA", ld, ld, ld, ld, ld, ld, ld, ld);
    var r81: c_int = printf("%Ld", ll);
    var r82: c_int = printf("%Li", ll);
    var r83: c_int = printf("%Lo", ull);
    var r84: c_int = printf("%Lu", ull);
    var r85: c_int = printf("%Lx", ull);
    var r86: c_int = printf("%LX", ull);
    var r87: c_int = printf("%Lc", i);
    var r88: c_int = printf("%Ls", s);
    var r89: c_int = printf("%Lp", p);
    var r90: c_int = printf("%Ln", n);
    var r91: c_int = printf("%d%i%o%u%x%X%f%F%e%E%g%G%a%A%c%s%p%n%%", i, i, u, u, u, u, d, d, d, d, d, d, d, d, i, s, p, n);
    var r92: c_int = printf("%-d%-i%-o%-u%-x%-X%-f%-F%-e%-E%-g%-G%-a%-A%-c%-s%-p", i, i, u, u, u, u, d, d, d, d, d, d, d, d, i, s, p);
    var r93: c_int = printf("%-n", n);
    var r94: c_int = printf("%+d%+i%+f%+F%+e%+E%+g%+G%+a%+A\n", i, i, d, d, d, d, d, d, d, d);
    var r95: c_int = printf("%+o", u);
    var r96: c_int = printf("%+u", u);
    var r97: c_int = printf("%+x", u);
    var r98: c_int = printf("%+X", u);
    var r99: c_int = printf("%+c", i);
    var r100: c_int = printf("%+s", s);
    var r101: c_int = printf("%+p", p);
    var r102: c_int = printf("%+n", n);
    var r103: c_int = printf("% +d", i);
    var r104: c_int = printf("%+ d", i);
    var r105: c_int = printf("% d% i% f% F% e% E% g% G% a% A\n", i, i, d, d, d, d, d, d, d, d);
    var r106: c_int = printf("% o", u);
    var r107: c_int = printf("% u", u);
    var r108: c_int = printf("% x", u);
    var r109: c_int = printf("% X", u);
    var r110: c_int = printf("% c", i);
    var r111: c_int = printf("% s", s);
    var r112: c_int = printf("% p", p);
    var r113: c_int = printf("% n", n);
    var r114: c_int = printf("%#o%#x%#X%#e%#E%#f%#F%#g%#G%#a%#A", u, u, u, d, d, d, d, d, d, d, d);
    var r115: c_int = printf("%#d", i);
    var r116: c_int = printf("%#i", i);
    var r117: c_int = printf("%#u", u);
    var r118: c_int = printf("%#c", i);
    var r119: c_int = printf("%#s", s);
    var r120: c_int = printf("%#p", p);
    var r121: c_int = printf("%#n", n);
    var r122: c_int = printf("%08d%08i%08o%08u%08x%08X%08e%08E%08f%08F%08g%08G%08a%08A", i, i, u, u, u, u, d, d, d, d, d, d, d, d);
    var r123: c_int = printf("%0c", i);
    var r124: c_int = printf("%0s", s);
    var r125: c_int = printf("%0p", p);
    var r126: c_int = printf("%0n", n);
    var r127: c_int = printf("%08.5d", i);
    var r128: c_int = printf("%08.5i", i);
    var r129: c_int = printf("%08.5o", u);
    var r130: c_int = printf("%08.5u", u);
    var r131: c_int = printf("%08.5x", u);
    var r132: c_int = printf("%08.5X", u);
    var r133: c_int = printf("%08.5f%08.5F%08.5e%08.5E%08.5g%08.5G%08.5a%08.5A", d, d, d, d, d, d, d, d);
    var r134: c_int = printf("%-08d", i);
    var r135: c_int = printf("%-08i", i);
    var r136: c_int = printf("%-08o", u);
    var r137: c_int = printf("%-08u", u);
    var r138: c_int = printf("%-08x", u);
    var r139: c_int = printf("%-08X", u);
    var r140: c_int = printf("%-08e", d);
    var r141: c_int = printf("%-08E", d);
    var r142: c_int = printf("%-08f", d);
    var r143: c_int = printf("%-08F", d);
    var r144: c_int = printf("%-08g", d);
    var r145: c_int = printf("%-08G", d);
    var r146: c_int = printf("%-08a", d);
    var r147: c_int = printf("%-08A", d);
    var r148: c_int = printf("%hhn", s);
    var r149: c_int = printf("%hhn", us);
    return;
}
fn main() -> i32 {
    return 0;
}
