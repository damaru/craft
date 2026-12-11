// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c23-scanf-1.c
// tags: portable needs-libc c99
// c-note: dg-do compile, -std=c23 -pedantic -Wformat: the test checks
// acceptance/warnings for the C23 scanf features %b (suppressed %*b, width
// %2b, all length modifiers, the %L/%q extensions) and the %w8..%wf64
// width forms for each valid conversion, plus dg-warnings for %wN with
// bad conversions (a,A,c,e,E,f,F,g,G,p,s and scansets). SafeC has no
// format checking and no preprocessor, so #include "format.h" is resolved
// by hand as in ok_c23-printf-1.sc: uintmax_t becomes c_ulonglong,
// unsigned_ptrdiff_t becomes usize, and the least/fast types take their
// x86-64 widths (least8 == (unsigned) char, least16 == short, least32 ==
// int, least64/fast64 == long long, fast8 == char). Pointer parameters
// named i32/u32 &c. are suffixed p (bare i32 is a type name, E308). scanf
// is declared variadic in extern "C"; every format literal goes through a
// bound str var and raw_ptr(s) as ptr const c_char. The checker does not
// validate format strings against variadic arguments, so the
// warned-about forms type-check as written. main is added (the C file is
// compile-only with no main).
extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
}
    var fmt_0: str = "%*b";
    var fmt_1: str = "%2b";
    var fmt_2: str = "%hb%hhb%lb%llb%jb%zb%tb";
    var fmt_3: str = "%Lb";
    var fmt_4: str = "%qb";
    var fmt_5: str = "%w8d %w16d %w32d %w64d %wf8d %wf16d %wf32d %wf64d";
    var fmt_6: str = "%w8i %w16i %w32i %w64i %wf8i %wf16i %wf32i %wf64i";
    var fmt_7: str = "%w8b %w16b %w32b %w64b %wf8b %wf16b %wf32b %wf64b";
    var fmt_8: str = "%w8o %w16o %w32o %w64o %wf8o %wf16o %wf32o %wf64o";
    var fmt_9: str = "%w8u %w16u %w32u %w64u %wf8u %wf16u %wf32u %wf64u";
    var fmt_10: str = "%w8x %w16x %w32x %w64x %wf8x %wf16x %wf32x %wf64x";
    var fmt_11: str = "%w8X %w16X %w32X %w64X %wf8X %wf16X %wf32X %wf64X";
    var fmt_12: str = "%w8n %w16n %w32n %w64n %wf8n %wf16n %wf32n %wf64n";
    var fmt_13: str = "%w8a";
    var fmt_14: str = "%w16a";
    var fmt_15: str = "%w32a";
    var fmt_16: str = "%w64a";
    var fmt_17: str = "%wf8a";
    var fmt_18: str = "%wf16a";
    var fmt_19: str = "%wf32a";
    var fmt_20: str = "%wf64a";
    var fmt_21: str = "%w8A";
    var fmt_22: str = "%w16A";
    var fmt_23: str = "%w32A";
    var fmt_24: str = "%w64A";
    var fmt_25: str = "%wf8A";
    var fmt_26: str = "%wf16A";
    var fmt_27: str = "%wf32A";
    var fmt_28: str = "%wf64A";
    var fmt_29: str = "%w8c";
    var fmt_30: str = "%w16c";
    var fmt_31: str = "%w32c";
    var fmt_32: str = "%w64c";
    var fmt_33: str = "%wf8c";
    var fmt_34: str = "%wf16c";
    var fmt_35: str = "%wf32c";
    var fmt_36: str = "%wf64c";
    var fmt_37: str = "%w8e";
    var fmt_38: str = "%w16e";
    var fmt_39: str = "%w32e";
    var fmt_40: str = "%w64e";
    var fmt_41: str = "%wf8e";
    var fmt_42: str = "%wf16e";
    var fmt_43: str = "%wf32e";
    var fmt_44: str = "%wf64e";
    var fmt_45: str = "%w8E";
    var fmt_46: str = "%w16E";
    var fmt_47: str = "%w32E";
    var fmt_48: str = "%w64E";
    var fmt_49: str = "%wf8E";
    var fmt_50: str = "%wf16E";
    var fmt_51: str = "%wf32E";
    var fmt_52: str = "%wf64E";
    var fmt_53: str = "%w8f";
    var fmt_54: str = "%w16f";
    var fmt_55: str = "%w32f";
    var fmt_56: str = "%w64f";
    var fmt_57: str = "%wf8f";
    var fmt_58: str = "%wf16f";
    var fmt_59: str = "%wf32f";
    var fmt_60: str = "%wf64f";
    var fmt_61: str = "%w8F";
    var fmt_62: str = "%w16F";
    var fmt_63: str = "%w32F";
    var fmt_64: str = "%w64F";
    var fmt_65: str = "%wf8F";
    var fmt_66: str = "%wf16F";
    var fmt_67: str = "%wf32F";
    var fmt_68: str = "%wf64F";
    var fmt_69: str = "%w8g";
    var fmt_70: str = "%w16g";
    var fmt_71: str = "%w32g";
    var fmt_72: str = "%w64g";
    var fmt_73: str = "%wf8g";
    var fmt_74: str = "%wf16g";
    var fmt_75: str = "%wf32g";
    var fmt_76: str = "%wf64g";
    var fmt_77: str = "%w8G";
    var fmt_78: str = "%w16G";
    var fmt_79: str = "%w32G";
    var fmt_80: str = "%w64G";
    var fmt_81: str = "%wf8G";
    var fmt_82: str = "%wf16G";
    var fmt_83: str = "%wf32G";
    var fmt_84: str = "%wf64G";
    var fmt_85: str = "%w8p";
    var fmt_86: str = "%w16p";
    var fmt_87: str = "%w32p";
    var fmt_88: str = "%w64p";
    var fmt_89: str = "%wf8p";
    var fmt_90: str = "%wf16p";
    var fmt_91: str = "%wf32p";
    var fmt_92: str = "%wf64p";
    var fmt_93: str = "%w8s";
    var fmt_94: str = "%w16s";
    var fmt_95: str = "%w32s";
    var fmt_96: str = "%w64s";
    var fmt_97: str = "%wf8s";
    var fmt_98: str = "%wf16s";
    var fmt_99: str = "%wf32s";
    var fmt_100: str = "%wf64s";
    var fmt_101: str = "%w8[abc]";
    var fmt_102: str = "%w16[abc]";
    var fmt_103: str = "%w32[abc]";
    var fmt_104: str = "%w64[abc]";
    var fmt_105: str = "%wf8[abc]";
    var fmt_106: str = "%wf16[abc]";
    var fmt_107: str = "%wf32[abc]";
    var fmt_108: str = "%wf64[abc]";
fn foo(uip: ptr c_uint, uhp: ptr c_ushort, uhhp: ptr c_uchar, ulp: ptr c_ulong, ullp: ptr c_ulonglong, ujp: ptr c_ulonglong, zp: ptr usize, utp: ptr usize, i8p: ptr c_schar, i16p: ptr c_short, i32p: ptr i32, i64p: ptr c_longlong, u8p: ptr c_uchar, u16p: ptr c_ushort, u32p: ptr c_uint, u64p: ptr c_ulonglong, if8p: ptr c_schar, if16p: ptr c_short, if32p: ptr i32, if64p: ptr c_longlong, uf8p: ptr c_uchar, uf16p: ptr c_ushort, uf32p: ptr c_uint, uf64p: ptr c_ulonglong) -> void {
    var r0: c_int = scanf(raw_ptr(fmt_0) as ptr const c_char);
    var r1: c_int = scanf(raw_ptr(fmt_1) as ptr const c_char, uip);
    var r2: c_int = scanf(raw_ptr(fmt_2) as ptr const c_char, uhp, uhhp, ulp, ullp, ujp, zp, utp);
    var r3: c_int = scanf(raw_ptr(fmt_3) as ptr const c_char, ullp);
    var r4: c_int = scanf(raw_ptr(fmt_4) as ptr const c_char, ullp);
    var r5: c_int = scanf(raw_ptr(fmt_5) as ptr const c_char, i8p, i16p, i32p, i64p, if8p, if16p, if32p, if64p);
    var r6: c_int = scanf(raw_ptr(fmt_6) as ptr const c_char, i8p, i16p, i32p, i64p, if8p, if16p, if32p, if64p);
    var r7: c_int = scanf(raw_ptr(fmt_7) as ptr const c_char, u8p, u16p, u32p, u64p, uf8p, uf16p, uf32p, uf64p);
    var r8: c_int = scanf(raw_ptr(fmt_8) as ptr const c_char, u8p, u16p, u32p, u64p, uf8p, uf16p, uf32p, uf64p);
    var r9: c_int = scanf(raw_ptr(fmt_9) as ptr const c_char, u8p, u16p, u32p, u64p, uf8p, uf16p, uf32p, uf64p);
    var r10: c_int = scanf(raw_ptr(fmt_10) as ptr const c_char, u8p, u16p, u32p, u64p, uf8p, uf16p, uf32p, uf64p);
    var r11: c_int = scanf(raw_ptr(fmt_11) as ptr const c_char, u8p, u16p, u32p, u64p, uf8p, uf16p, uf32p, uf64p);
    var r12: c_int = scanf(raw_ptr(fmt_12) as ptr const c_char, i8p, i16p, i32p, i64p, if8p, if16p, if32p, if64p);
    var r13: c_int = scanf(raw_ptr(fmt_13) as ptr const c_char, i8p);
    var r14: c_int = scanf(raw_ptr(fmt_14) as ptr const c_char, i16p);
    var r15: c_int = scanf(raw_ptr(fmt_15) as ptr const c_char, i32p);
    var r16: c_int = scanf(raw_ptr(fmt_16) as ptr const c_char, i64p);
    var r17: c_int = scanf(raw_ptr(fmt_17) as ptr const c_char, if8p);
    var r18: c_int = scanf(raw_ptr(fmt_18) as ptr const c_char, if16p);
    var r19: c_int = scanf(raw_ptr(fmt_19) as ptr const c_char, if32p);
    var r20: c_int = scanf(raw_ptr(fmt_20) as ptr const c_char, if64p);
    var r21: c_int = scanf(raw_ptr(fmt_21) as ptr const c_char, i8p);
    var r22: c_int = scanf(raw_ptr(fmt_22) as ptr const c_char, i16p);
    var r23: c_int = scanf(raw_ptr(fmt_23) as ptr const c_char, i32p);
    var r24: c_int = scanf(raw_ptr(fmt_24) as ptr const c_char, i64p);
    var r25: c_int = scanf(raw_ptr(fmt_25) as ptr const c_char, if8p);
    var r26: c_int = scanf(raw_ptr(fmt_26) as ptr const c_char, if16p);
    var r27: c_int = scanf(raw_ptr(fmt_27) as ptr const c_char, if32p);
    var r28: c_int = scanf(raw_ptr(fmt_28) as ptr const c_char, if64p);
    var r29: c_int = scanf(raw_ptr(fmt_29) as ptr const c_char, i8p);
    var r30: c_int = scanf(raw_ptr(fmt_30) as ptr const c_char, i16p);
    var r31: c_int = scanf(raw_ptr(fmt_31) as ptr const c_char, i32p);
    var r32: c_int = scanf(raw_ptr(fmt_32) as ptr const c_char, i64p);
    var r33: c_int = scanf(raw_ptr(fmt_33) as ptr const c_char, if8p);
    var r34: c_int = scanf(raw_ptr(fmt_34) as ptr const c_char, if16p);
    var r35: c_int = scanf(raw_ptr(fmt_35) as ptr const c_char, if32p);
    var r36: c_int = scanf(raw_ptr(fmt_36) as ptr const c_char, if64p);
    var r37: c_int = scanf(raw_ptr(fmt_37) as ptr const c_char, i8p);
    var r38: c_int = scanf(raw_ptr(fmt_38) as ptr const c_char, i16p);
    var r39: c_int = scanf(raw_ptr(fmt_39) as ptr const c_char, i32p);
    var r40: c_int = scanf(raw_ptr(fmt_40) as ptr const c_char, i64p);
    var r41: c_int = scanf(raw_ptr(fmt_41) as ptr const c_char, if8p);
    var r42: c_int = scanf(raw_ptr(fmt_42) as ptr const c_char, if16p);
    var r43: c_int = scanf(raw_ptr(fmt_43) as ptr const c_char, if32p);
    var r44: c_int = scanf(raw_ptr(fmt_44) as ptr const c_char, if64p);
    var r45: c_int = scanf(raw_ptr(fmt_45) as ptr const c_char, i8p);
    var r46: c_int = scanf(raw_ptr(fmt_46) as ptr const c_char, i16p);
    var r47: c_int = scanf(raw_ptr(fmt_47) as ptr const c_char, i32p);
    var r48: c_int = scanf(raw_ptr(fmt_48) as ptr const c_char, i64p);
    var r49: c_int = scanf(raw_ptr(fmt_49) as ptr const c_char, if8p);
    var r50: c_int = scanf(raw_ptr(fmt_50) as ptr const c_char, if16p);
    var r51: c_int = scanf(raw_ptr(fmt_51) as ptr const c_char, if32p);
    var r52: c_int = scanf(raw_ptr(fmt_52) as ptr const c_char, if64p);
    var r53: c_int = scanf(raw_ptr(fmt_53) as ptr const c_char, i8p);
    var r54: c_int = scanf(raw_ptr(fmt_54) as ptr const c_char, i16p);
    var r55: c_int = scanf(raw_ptr(fmt_55) as ptr const c_char, i32p);
    var r56: c_int = scanf(raw_ptr(fmt_56) as ptr const c_char, i64p);
    var r57: c_int = scanf(raw_ptr(fmt_57) as ptr const c_char, if8p);
    var r58: c_int = scanf(raw_ptr(fmt_58) as ptr const c_char, if16p);
    var r59: c_int = scanf(raw_ptr(fmt_59) as ptr const c_char, if32p);
    var r60: c_int = scanf(raw_ptr(fmt_60) as ptr const c_char, if64p);
    var r61: c_int = scanf(raw_ptr(fmt_61) as ptr const c_char, i8p);
    var r62: c_int = scanf(raw_ptr(fmt_62) as ptr const c_char, i16p);
    var r63: c_int = scanf(raw_ptr(fmt_63) as ptr const c_char, i32p);
    var r64: c_int = scanf(raw_ptr(fmt_64) as ptr const c_char, i64p);
    var r65: c_int = scanf(raw_ptr(fmt_65) as ptr const c_char, if8p);
    var r66: c_int = scanf(raw_ptr(fmt_66) as ptr const c_char, if16p);
    var r67: c_int = scanf(raw_ptr(fmt_67) as ptr const c_char, if32p);
    var r68: c_int = scanf(raw_ptr(fmt_68) as ptr const c_char, if64p);
    var r69: c_int = scanf(raw_ptr(fmt_69) as ptr const c_char, i8p);
    var r70: c_int = scanf(raw_ptr(fmt_70) as ptr const c_char, i16p);
    var r71: c_int = scanf(raw_ptr(fmt_71) as ptr const c_char, i32p);
    var r72: c_int = scanf(raw_ptr(fmt_72) as ptr const c_char, i64p);
    var r73: c_int = scanf(raw_ptr(fmt_73) as ptr const c_char, if8p);
    var r74: c_int = scanf(raw_ptr(fmt_74) as ptr const c_char, if16p);
    var r75: c_int = scanf(raw_ptr(fmt_75) as ptr const c_char, if32p);
    var r76: c_int = scanf(raw_ptr(fmt_76) as ptr const c_char, if64p);
    var r77: c_int = scanf(raw_ptr(fmt_77) as ptr const c_char, i8p);
    var r78: c_int = scanf(raw_ptr(fmt_78) as ptr const c_char, i16p);
    var r79: c_int = scanf(raw_ptr(fmt_79) as ptr const c_char, i32p);
    var r80: c_int = scanf(raw_ptr(fmt_80) as ptr const c_char, i64p);
    var r81: c_int = scanf(raw_ptr(fmt_81) as ptr const c_char, if8p);
    var r82: c_int = scanf(raw_ptr(fmt_82) as ptr const c_char, if16p);
    var r83: c_int = scanf(raw_ptr(fmt_83) as ptr const c_char, if32p);
    var r84: c_int = scanf(raw_ptr(fmt_84) as ptr const c_char, if64p);
    var r85: c_int = scanf(raw_ptr(fmt_85) as ptr const c_char, i8p);
    var r86: c_int = scanf(raw_ptr(fmt_86) as ptr const c_char, i16p);
    var r87: c_int = scanf(raw_ptr(fmt_87) as ptr const c_char, i32p);
    var r88: c_int = scanf(raw_ptr(fmt_88) as ptr const c_char, i64p);
    var r89: c_int = scanf(raw_ptr(fmt_89) as ptr const c_char, if8p);
    var r90: c_int = scanf(raw_ptr(fmt_90) as ptr const c_char, if16p);
    var r91: c_int = scanf(raw_ptr(fmt_91) as ptr const c_char, if32p);
    var r92: c_int = scanf(raw_ptr(fmt_92) as ptr const c_char, if64p);
    var r93: c_int = scanf(raw_ptr(fmt_93) as ptr const c_char, i8p);
    var r94: c_int = scanf(raw_ptr(fmt_94) as ptr const c_char, i16p);
    var r95: c_int = scanf(raw_ptr(fmt_95) as ptr const c_char, i32p);
    var r96: c_int = scanf(raw_ptr(fmt_96) as ptr const c_char, i64p);
    var r97: c_int = scanf(raw_ptr(fmt_97) as ptr const c_char, if8p);
    var r98: c_int = scanf(raw_ptr(fmt_98) as ptr const c_char, if16p);
    var r99: c_int = scanf(raw_ptr(fmt_99) as ptr const c_char, if32p);
    var r100: c_int = scanf(raw_ptr(fmt_100) as ptr const c_char, if64p);
    var r101: c_int = scanf(raw_ptr(fmt_101) as ptr const c_char, i8p);
    var r102: c_int = scanf(raw_ptr(fmt_102) as ptr const c_char, i16p);
    var r103: c_int = scanf(raw_ptr(fmt_103) as ptr const c_char, i32p);
    var r104: c_int = scanf(raw_ptr(fmt_104) as ptr const c_char, i64p);
    var r105: c_int = scanf(raw_ptr(fmt_105) as ptr const c_char, if8p);
    var r106: c_int = scanf(raw_ptr(fmt_106) as ptr const c_char, if16p);
    var r107: c_int = scanf(raw_ptr(fmt_107) as ptr const c_char, if32p);
    var r108: c_int = scanf(raw_ptr(fmt_108) as ptr const c_char, if64p);
    return;
}
fn main() -> i32 {
    return 0;
}
