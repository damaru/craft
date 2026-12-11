// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_c90-scanf-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat; the MS
// c-note: twin of ok_c90-scanf-1.sc: checks scanf format handling
// c-note: for C90 features (zero-width/width, assignment
// c-note: suppression, %% forms, %h/%l/%L modifiers incl. the C94
// c-note: long-double forms, scansets, bad argument types, writes
// c-note: into const, wrong counts, embedded NULs, NULL format,
// c-note: trailing bare %). Two differences from the twin: %hs/%hc
// c-note: take hp (not s) and there is no %Le line. SafeC has no
// c-note: format checking and no preprocessor, so the #include
// c-note: "format.h" is hand-resolved: llong/ullong are
// c-note: c_longlong/c_ulonglong, intmax_t has no SafeC primitive
// c-note: so jp is ptr c_longlong, wchar_t likewise ptr c_int;
// c-note: scanf is declared variadic in extern "C". Every format
// c-note: literal goes through a str var and raw_ptr(s) as ptr
// c-note: const c_char; embedded-NUL formats keep \0 spelling.
// c-note: Bare null arguments abort the checker (E311), so NULL
// c-note: and (int *)0 are bound in typed ptr vars first. The
// c-note: checker does not validate format strings.
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(ip: ptr i32, uip: ptr c_uint, hp: ptr c_short, uhp: ptr c_ushort, lp: ptr c_long, ulp: ptr c_ulong, fp: ptr f32, dp: ptr f64, ldp: ptr f64, s: ptr c_char, ss: ptr c_schar, us: ptr c_uchar, pp: ptr ptr void, n: ptr i32, llp: ptr c_longlong, ullp: ptr c_ulonglong, ls: ptr c_int, cip: ptr const i32, cn: ptr const i32, cs: ptr const c_char, ppc: ptr const ptr void, pcp: ptr ptr const void, hn: ptr c_short, ln: ptr c_long, p: ptr void, sp: ptr ptr c_char, ppv: ptr ptr void) -> void {
    var f0: str = "%d";
    var f1: str = "%*d";
    var f2: str = "%3d";
    var f3: str = "%hd";
    var f4: str = "%3ld";
    var f5: str = "%*3d";
    var f6: str = "%d %ld";
    var f7: str = "%%";
    var f8: str = "%*%";
    var f9: str = "%*%\n";
    var f10: str = "%4%";
    var f11: str = "%4%\n";
    var f12: str = "%h%";
    var f13: str = "%h%\n";
    var f14: str = "%*d%*i%*o%*u%*x%*X%*e%*E%*f%*g%*G%*s%*[abc]%*c%*p";
    var f15: str = "%*2d%*8s%*3c";
    var f16: str = "%*n";
    var f17: str = "%*hd";
    var f18: str = "%2d%3i%4o%5u%6x%7X%8e%9E%10f%11g%12G%13s%14[abc]%15c%16p";
    var f19: str = "%0d";
    var f20: str = "%3n";
    var f21: str = "%hd%hi%ho%hu%hx%hX%hn";
    var f22: str = "%he";
    var f23: str = "%hE";
    var f24: str = "%hf";
    var f25: str = "%hg";
    var f26: str = "%hG";
    var f27: str = "%hs";
    var f28: str = "%h[ac]";
    var f29: str = "%hc";
    var f30: str = "%hp";
    var f31: str = "%h";
    var f32: str = "%h.";
    var f33: str = "%ld%li%lo%lu%lx%lX%ln";
    var f34: str = "%le%lE%lf%lg%lG";
    var f35: str = "%lp";
    var f36: str = "%ls";
    var f37: str = "%l[ac]";
    var f38: str = "%lc";
    var f40: str = "%Ld";
    var f41: str = "%Li";
    var f42: str = "%Lo";
    var f43: str = "%Lu";
    var f44: str = "%Lx";
    var f45: str = "%LX";
    var f46: str = "%Ls";
    var f47: str = "%L[ac]";
    var f48: str = "%Lc";
    var f49: str = "%Lp";
    var f50: str = "%Ln";
    var f51: str = "%d%i%o%u%x%X%e%E%f%g%G%s%[abc]%c%p%n%%";
    var f52: str = "%2s%3s%4c%5c%6[abc]%7[abc]";
    var f53: str = "%[%d]%d";
    var f54: str = "%[^%d]%d";
    var f55: str = "%[]%d]%d";
    var f56: str = "%[^]%d]%d";
    var f57: str = "%[]abcd";
    var f58: str = "%p";
    var f59: str = "%s";
    var f60: str = "%n";
    var f61: str = "%d%d";
    var r0: c_int = scanf(raw_ptr(f0) as ptr const c_char, ip);
    var r1: c_int = scanf(raw_ptr(f1) as ptr const c_char);
    var r2: c_int = scanf(raw_ptr(f2) as ptr const c_char, ip);
    var r3: c_int = scanf(raw_ptr(f3) as ptr const c_char, hp);
    var r4: c_int = scanf(raw_ptr(f4) as ptr const c_char, lp);
    var r5: c_int = scanf(raw_ptr(f5) as ptr const c_char);
    var r6: c_int = scanf(raw_ptr(f6) as ptr const c_char, ip, lp);
    var r7: c_int = scanf(raw_ptr(f7) as ptr const c_char);
    var r8: c_int = scanf(raw_ptr(f8) as ptr const c_char);
    var r9: c_int = scanf(raw_ptr(f9) as ptr const c_char);
    var r10: c_int = scanf(raw_ptr(f10) as ptr const c_char);
    var r11: c_int = scanf(raw_ptr(f11) as ptr const c_char);
    var r12: c_int = scanf(raw_ptr(f12) as ptr const c_char);
    var r13: c_int = scanf(raw_ptr(f13) as ptr const c_char);
    var r14: c_int = scanf(raw_ptr(f14) as ptr const c_char);
    var r15: c_int = scanf(raw_ptr(f15) as ptr const c_char);
    var r16: c_int = scanf(raw_ptr(f16) as ptr const c_char, n);
    var r17: c_int = scanf(raw_ptr(f17) as ptr const c_char);
    var r18: c_int = scanf(raw_ptr(f18) as ptr const c_char, ip, ip, uip, uip, uip, uip, fp, fp, fp, fp, fp, s, s, s, pp);
    var r19: c_int = scanf(raw_ptr(f19) as ptr const c_char, ip);
    var r20: c_int = scanf(raw_ptr(f20) as ptr const c_char, n);
    var r21: c_int = scanf(raw_ptr(f21) as ptr const c_char, hp, hp, uhp, uhp, uhp, uhp, hn);
    var r22: c_int = scanf(raw_ptr(f22) as ptr const c_char, fp);
    var r23: c_int = scanf(raw_ptr(f23) as ptr const c_char, fp);
    var r24: c_int = scanf(raw_ptr(f24) as ptr const c_char, fp);
    var r25: c_int = scanf(raw_ptr(f25) as ptr const c_char, fp);
    var r26: c_int = scanf(raw_ptr(f26) as ptr const c_char, fp);
    var r27: c_int = scanf(raw_ptr(f27) as ptr const c_char, hp);
    var r28: c_int = scanf(raw_ptr(f28) as ptr const c_char, s);
    var r29: c_int = scanf(raw_ptr(f29) as ptr const c_char, hp);
    var r30: c_int = scanf(raw_ptr(f30) as ptr const c_char, pp);
    var r31: c_int = scanf(raw_ptr(f31) as ptr const c_char);
    var r32: c_int = scanf(raw_ptr(f32) as ptr const c_char);
    var r33: c_int = scanf(raw_ptr(f33) as ptr const c_char, lp, lp, ulp, ulp, ulp, ulp, ln);
    var r34: c_int = scanf(raw_ptr(f34) as ptr const c_char, dp, dp, dp, dp, dp);
    var r35: c_int = scanf(raw_ptr(f35) as ptr const c_char, pp);
    var r36: c_int = scanf(raw_ptr(f36) as ptr const c_char, ls);
    var r37: c_int = scanf(raw_ptr(f37) as ptr const c_char, ls);
    var r38: c_int = scanf(raw_ptr(f38) as ptr const c_char, ls);
    var r40: c_int = scanf(raw_ptr(f40) as ptr const c_char, llp);
    var r41: c_int = scanf(raw_ptr(f41) as ptr const c_char, llp);
    var r42: c_int = scanf(raw_ptr(f42) as ptr const c_char, ullp);
    var r43: c_int = scanf(raw_ptr(f43) as ptr const c_char, ullp);
    var r44: c_int = scanf(raw_ptr(f44) as ptr const c_char, ullp);
    var r45: c_int = scanf(raw_ptr(f45) as ptr const c_char, ullp);
    var r46: c_int = scanf(raw_ptr(f46) as ptr const c_char, s);
    var r47: c_int = scanf(raw_ptr(f47) as ptr const c_char, s);
    var r48: c_int = scanf(raw_ptr(f48) as ptr const c_char, s);
    var r49: c_int = scanf(raw_ptr(f49) as ptr const c_char, pp);
    var r50: c_int = scanf(raw_ptr(f50) as ptr const c_char, n);
    var r51: c_int = scanf(raw_ptr(f51) as ptr const c_char, ip, ip, uip, uip, uip, uip, fp, fp, fp, fp, fp, s, s, s, pp, n);
    var r52: c_int = scanf(raw_ptr(f52) as ptr const c_char, ss, us, ss, us, ss, us);
    var r53: c_int = scanf(raw_ptr(f53) as ptr const c_char, s, ip);
    var r54: c_int = scanf(raw_ptr(f54) as ptr const c_char, s, ip);
    var r55: c_int = scanf(raw_ptr(f55) as ptr const c_char, s, ip);
    var r56: c_int = scanf(raw_ptr(f56) as ptr const c_char, s, ip);
    var r57: c_int = scanf(raw_ptr(f53) as ptr const c_char, s, ip);
    var r58: c_int = scanf(raw_ptr(f57) as ptr const c_char, s);
    var r59: c_int = scanf(raw_ptr(f0) as ptr const c_char, lp);
    var r60: c_int = scanf(raw_ptr(f0) as ptr const c_char, uip);
    var r61: c_int = scanf(raw_ptr(f0) as ptr const c_char, pp);
    var r62: c_int = scanf(raw_ptr(f58) as ptr const c_char, ppc);
    var r63: c_int = scanf(raw_ptr(f58) as ptr const c_char, ppv);
    var r64: c_int = scanf(raw_ptr(f59) as ptr const c_char, n);
    var r65: c_int = scanf(raw_ptr(f59) as ptr const c_char, p);
    var r66: c_int = scanf(raw_ptr(f58) as ptr const c_char, p);
    var r67: c_int = scanf(raw_ptr(f58) as ptr const c_char, sp);
    var r68: c_int = scanf(raw_ptr(f0) as ptr const c_char, cip);
    var r69: c_int = scanf(raw_ptr(f60) as ptr const c_char, cn);
    var r70: c_int = scanf(raw_ptr(f59) as ptr const c_char, cs);
    var r71: c_int = scanf(raw_ptr(f58) as ptr const c_char, pcp);
    var r72: c_int = scanf(raw_ptr(f61) as ptr const c_char, ip);
    var r73: c_int = scanf(raw_ptr(f0) as ptr const c_char, ip, ip);
    var fnul: str = "\0";
    var fd0: str = "%d\0";
    var fd0d: str = "%d\0%d";
    var nfmt: ptr const c_char = null;
    var np: ptr i32 = null;
    var rA: c_int = scanf(raw_ptr(fnul) as ptr const c_char);
    var rB: c_int = scanf(raw_ptr(fd0) as ptr const c_char, ip);
    var rC: c_int = scanf(raw_ptr(fd0d) as ptr const c_char, ip, ip);
    var rD: c_int = scanf(nfmt);
    var fbare: str = "%";
    var rE: c_int = scanf(raw_ptr(fbare) as ptr const c_char);
    var rF: c_int = scanf(raw_ptr(f0) as ptr const c_char, np);
    return;
}
fn main() -> i32 {
    return 0;
}
