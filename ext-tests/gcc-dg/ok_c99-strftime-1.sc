// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c99-strftime-1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=iso9899:1999 -pedantic -Wformat -Wformat-y2k;
// c-note: the test checks acceptance of the C99 strftime formats, warnings
// c-note: for the 2-digit-year forms (%D/%g/%y/%Oy, %c/%Ec/%x/%Ex/%Ey in some
// c-note: locales), and warnings for bad %E/%O uses (multiple/together, %Ea..).
// c-note: SafeC has no format checking and no preprocessor, so #include
// c-note: "format.h" is resolved by hand (only strftime is used): struct tm
// c-note: is opaque there, so it becomes an empty named struct and const
// c-note: struct tm * becomes ptr const Tm; format literals are passed
// c-note: verbatim (as in ok_c90-strftime-1.sc). The checker does not
// c-note: validate format strings, so warned-about forms type-check as
// c-note: written. main is added (the C file is compile-only with no main).
extern "C" {
    fn strftime(s: ptr c_char, n: usize, fmt: ptr const c_char, tp: ptr const Tm) -> usize;
}
struct Tm { dummy: i32 }
fn foo(s: ptr c_char, m: usize, tp: ptr const Tm) -> void {
    var r0: usize = strftime(s, m, "%a%A%b%B%C%d%e%F%G%h%H%I%j%m%M%p%R%S%t%T%u%U%V%w%W%X%Y%z%Z%%", tp);
    var r1: usize = strftime(s, m, "%EC%EX%EY%Od%Oe%OH%OI%Om%OM%OS%Ou%OU%OV%Ow%OW", tp);
    var r2: usize = strftime(s, m, "%D", tp);
    var r3: usize = strftime(s, m, "%g", tp);
    var r4: usize = strftime(s, m, "%y", tp);
    var r5: usize = strftime(s, m, "%Oy", tp);
    var r6: usize = strftime(s, m, "%c", tp);
    var r7: usize = strftime(s, m, "%Ec", tp);
    var r8: usize = strftime(s, m, "%x", tp);
    var r9: usize = strftime(s, m, "%Ex", tp);
    var r10: usize = strftime(s, m, "%Ey", tp);
    var r11: usize = strftime(s, m, "%EEY", tp);
    var r12: usize = strftime(s, m, "%EOy", tp);
    var r13: usize = strftime(s, m, "%OEy", tp);
    var r14: usize = strftime(s, m, "%OOV", tp);
    var r15: usize = strftime(s, m, "%Ea", tp);
    var r16: usize = strftime(s, m, "%EA", tp);
    var r17: usize = strftime(s, m, "%Eb", tp);
    var r18: usize = strftime(s, m, "%EB", tp);
    var r19: usize = strftime(s, m, "%Ed", tp);
    var r20: usize = strftime(s, m, "%ED", tp);
    var r21: usize = strftime(s, m, "%Ee", tp);
    var r22: usize = strftime(s, m, "%EF", tp);
    var r23: usize = strftime(s, m, "%Eg", tp);
    var r24: usize = strftime(s, m, "%EG", tp);
    var r25: usize = strftime(s, m, "%Eh", tp);
    var r26: usize = strftime(s, m, "%EH", tp);
    var r27: usize = strftime(s, m, "%EI", tp);
    var r28: usize = strftime(s, m, "%Ej", tp);
    var r29: usize = strftime(s, m, "%Em", tp);
    var r30: usize = strftime(s, m, "%EM", tp);
    var r31: usize = strftime(s, m, "%En", tp);
    var r32: usize = strftime(s, m, "%Ep", tp);
    var r33: usize = strftime(s, m, "%Er", tp);
    var r34: usize = strftime(s, m, "%ER", tp);
    var r35: usize = strftime(s, m, "%ES", tp);
    var r36: usize = strftime(s, m, "%Et", tp);
    var r37: usize = strftime(s, m, "%ET", tp);
    var r38: usize = strftime(s, m, "%Eu", tp);
    var r39: usize = strftime(s, m, "%EU", tp);
    var r40: usize = strftime(s, m, "%EV", tp);
    var r41: usize = strftime(s, m, "%Ew", tp);
    var r42: usize = strftime(s, m, "%EW", tp);
    var r43: usize = strftime(s, m, "%Ez", tp);
    var r44: usize = strftime(s, m, "%EZ", tp);
    var r45: usize = strftime(s, m, "%E%", tp);
    var r46: usize = strftime(s, m, "%Oa", tp);
    var r47: usize = strftime(s, m, "%OA", tp);
    var r48: usize = strftime(s, m, "%Ob", tp);
    var r49: usize = strftime(s, m, "%OB", tp);
    var r50: usize = strftime(s, m, "%Oc", tp);
    var r51: usize = strftime(s, m, "%OC", tp);
    var r52: usize = strftime(s, m, "%OD", tp);
    var r53: usize = strftime(s, m, "%OF", tp);
    var r54: usize = strftime(s, m, "%Og", tp);
    var r55: usize = strftime(s, m, "%OG", tp);
    var r56: usize = strftime(s, m, "%Oh", tp);
    var r57: usize = strftime(s, m, "%Oj", tp);
    var r58: usize = strftime(s, m, "%On", tp);
    var r59: usize = strftime(s, m, "%Op", tp);
    var r60: usize = strftime(s, m, "%Or", tp);
    var r61: usize = strftime(s, m, "%OR", tp);
    var r62: usize = strftime(s, m, "%Ot", tp);
    var r63: usize = strftime(s, m, "%OT", tp);
    var r64: usize = strftime(s, m, "%Ox", tp);
    var r65: usize = strftime(s, m, "%OX", tp);
    var r66: usize = strftime(s, m, "%OY", tp);
    var r67: usize = strftime(s, m, "%Oz", tp);
    var r68: usize = strftime(s, m, "%OZ", tp);
    var r69: usize = strftime(s, m, "%O%", tp);
    return;
}
fn main() -> i32 {
    return 0;
}
