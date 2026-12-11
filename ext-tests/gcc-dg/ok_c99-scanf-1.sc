// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c99-scanf-1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=iso9899:1999 -pedantic -Wformat; the test
// c-note: checks C99 scanf assignment suppression and widths, the
// c-note: %h/%hh/%l/%ll/%j/%z/%t/%L length-modifier constructions
// c-note: (valid and invalid), every bare conversion, and the %a
// c-note: allocation forms. SafeC has no format checking and no
// c-note: preprocessor, so #include "format.h" is resolved by hand
// c-note: (only scanf is used): wchar_t is c_int (the 32-bit wide
// c-note: spelling of c-tests/ok_00220.sc), signed_size_t/ptrdiff_t
// c-note: become isize, intmax_t/uintmax_t have no SafeC primitive so
// c-note: they become c_longlong/c_ulonglong (ok_c23-printf-1.sc),
// c-note: signed char */unsigned char * become ptr c_schar/ptr
// c-note: c_uchar, long double * becomes ptr f64 (ok_00204.sc), and
// c-note: void ** becomes ptr ptr void. The checker does not validate
// c-note: format strings against variadic arguments, so the
// c-note: warned-about forms type-check as written. main is added
// c-note: (compile-only C file, no main).
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(ip: ptr i32, uip: ptr c_uint, hp: ptr c_short, uhp: ptr c_ushort, hhp: ptr c_schar, uhhp: ptr c_uchar, lp: ptr c_long, ulp: ptr c_ulong, fp: ptr f32, dp: ptr f64, ldp: ptr f64, s: ptr c_char, pp: ptr ptr void, n: ptr i32, llp: ptr c_longlong, ullp: ptr c_ulonglong, ls: ptr c_int, hn: ptr c_short, hhn: ptr c_schar, ln: ptr c_long, lln: ptr c_longlong, jp: ptr c_longlong, ujp: ptr c_ulonglong, jn: ptr c_longlong, zp: ptr usize, szp: ptr isize, zn: ptr isize, tp: ptr isize, utp: ptr usize, tn: ptr isize) -> void {
    var r0: c_int = scanf("%*d%*i%*o%*u%*x%*X%*a%*A%*e%*E%*f%*F%*g%*G%*s%*[abc]%*c%*p");
    var r1: c_int = scanf("%*2d%*8s%*3c");
    var r2: c_int = scanf("%*n", n);
    var r3: c_int = scanf("%*hd");
    var r4: c_int = scanf("%2d%3i%4o%5u%6x%7X%8a%9A%10e%11E%12f%13F%14g%15G%16s%3[abc]%4c%5p", ip, ip, uip, uip, uip, uip, fp, fp, fp, fp, fp, fp, fp, fp, s, s, s, pp);
    var r5: c_int = scanf("%0d", ip);
    var r6: c_int = scanf("%3n", n);
    var r7: c_int = scanf("%hd%hi%ho%hu%hx%hX%hn", hp, hp, uhp, uhp, uhp, uhp, hn);
    var r8: c_int = scanf("%ha", fp);
    var r9: c_int = scanf("%hA", fp);
    var r10: c_int = scanf("%he", fp);
    var r11: c_int = scanf("%hE", fp);
    var r12: c_int = scanf("%hf", fp);
    var r13: c_int = scanf("%hF", fp);
    var r14: c_int = scanf("%hg", fp);
    var r15: c_int = scanf("%hG", fp);
    var r16: c_int = scanf("%hs", s);
    var r17: c_int = scanf("%h[ac]", s);
    var r18: c_int = scanf("%hc", s);
    var r19: c_int = scanf("%hp", pp);
    var r20: c_int = scanf("%hhd%hhi%hho%hhu%hhx%hhX%hhn", hhp, hhp, uhhp, uhhp, uhhp, uhhp, hhn);
    var r21: c_int = scanf("%hha", fp);
    var r22: c_int = scanf("%hhA", fp);
    var r23: c_int = scanf("%hhe", fp);
    var r24: c_int = scanf("%hhE", fp);
    var r25: c_int = scanf("%hhf", fp);
    var r26: c_int = scanf("%hhF", fp);
    var r27: c_int = scanf("%hhg", fp);
    var r28: c_int = scanf("%hhG", fp);
    var r29: c_int = scanf("%hhs", s);
    var r30: c_int = scanf("%hh[ac]", s);
    var r31: c_int = scanf("%hhc", s);
    var r32: c_int = scanf("%hhp", pp);
    var r33: c_int = scanf("%ld%li%lo%lu%lx%lX%ln", lp, lp, ulp, ulp, ulp, ulp, ln);
    var r34: c_int = scanf("%la%lA%le%lE%lf%lF%lg%lG", dp, dp, dp, dp, dp, dp, dp, dp);
    var r35: c_int = scanf("%lp", pp);
    var r36: c_int = scanf("%ls", ls);
    var r37: c_int = scanf("%l[ac]", ls);
    var r38: c_int = scanf("%lc", ls);
    var r39: c_int = scanf("%lld%lli%llo%llu%llx%llX%lln", llp, llp, ullp, ullp, ullp, ullp, lln);
    var r40: c_int = scanf("%lla", fp);
    var r41: c_int = scanf("%llA", fp);
    var r42: c_int = scanf("%lle", fp);
    var r43: c_int = scanf("%llE", fp);
    var r44: c_int = scanf("%llf", fp);
    var r45: c_int = scanf("%llF", fp);
    var r46: c_int = scanf("%llg", fp);
    var r47: c_int = scanf("%llG", fp);
    var r48: c_int = scanf("%lls", s);
    var r49: c_int = scanf("%ll[ac]", s);
    var r50: c_int = scanf("%llc", s);
    var r51: c_int = scanf("%llp", pp);
    var r52: c_int = scanf("%jd%ji%jo%ju%jx%jX%jn", jp, jp, ujp, ujp, ujp, ujp, jn);
    var r53: c_int = scanf("%ja", fp);
    var r54: c_int = scanf("%jA", fp);
    var r55: c_int = scanf("%je", fp);
    var r56: c_int = scanf("%jE", fp);
    var r57: c_int = scanf("%jf", fp);
    var r58: c_int = scanf("%jF", fp);
    var r59: c_int = scanf("%jg", fp);
    var r60: c_int = scanf("%jG", fp);
    var r61: c_int = scanf("%js", s);
    var r62: c_int = scanf("%j[ac]", s);
    var r63: c_int = scanf("%jc", s);
    var r64: c_int = scanf("%jp", pp);
    var r65: c_int = scanf("%zd%zi%zo%zu%zx%zX%zn", szp, szp, zp, zp, zp, zp, zn);
    var r66: c_int = scanf("%za", fp);
    var r67: c_int = scanf("%zA", fp);
    var r68: c_int = scanf("%ze", fp);
    var r69: c_int = scanf("%zE", fp);
    var r70: c_int = scanf("%zf", fp);
    var r71: c_int = scanf("%zF", fp);
    var r72: c_int = scanf("%zg", fp);
    var r73: c_int = scanf("%zG", fp);
    var r74: c_int = scanf("%zs", s);
    var r75: c_int = scanf("%z[ac]", s);
    var r76: c_int = scanf("%zc", s);
    var r77: c_int = scanf("%zp", pp);
    var r78: c_int = scanf("%td%ti%to%tu%tx%tX%tn", tp, tp, utp, utp, utp, utp, tn);
    var r79: c_int = scanf("%ta", fp);
    var r80: c_int = scanf("%tA", fp);
    var r81: c_int = scanf("%te", fp);
    var r82: c_int = scanf("%tE", fp);
    var r83: c_int = scanf("%tf", fp);
    var r84: c_int = scanf("%tF", fp);
    var r85: c_int = scanf("%tg", fp);
    var r86: c_int = scanf("%tG", fp);
    var r87: c_int = scanf("%ts", s);
    var r88: c_int = scanf("%t[ac]", s);
    var r89: c_int = scanf("%tc", s);
    var r90: c_int = scanf("%tp", pp);
    var r91: c_int = scanf("%La%LA%Le%LE%Lf%LF%Lg%LG", ldp, ldp, ldp, ldp, ldp, ldp, ldp, ldp);
    var r92: c_int = scanf("%Ld", llp);
    var r93: c_int = scanf("%Li", llp);
    var r94: c_int = scanf("%Lo", ullp);
    var r95: c_int = scanf("%Lu", ullp);
    var r96: c_int = scanf("%Lx", ullp);
    var r97: c_int = scanf("%LX", ullp);
    var r98: c_int = scanf("%Ls", s);
    var r99: c_int = scanf("%L[ac]", s);
    var r100: c_int = scanf("%Lc", s);
    var r101: c_int = scanf("%Lp", pp);
    var r102: c_int = scanf("%Ln", n);
    var r103: c_int = scanf("%d%i%o%u%x%X%a%A%e%E%f%F%g%G%s%[abc]%c%p%n%%", ip, ip, uip, uip, uip, uip, fp, fp, fp, fp, fp, fp, fp, fp, s, s, s, pp, n);
    var r104: c_int = scanf("%as", fp);
    var r105: c_int = scanf("%a[", fp);
    var r106: c_int = scanf("%hhd", uhhp);
    var r107: c_int = scanf("%hhu", hhp);
    return;
}
fn main() -> i32 {
    return 0;
}
