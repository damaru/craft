// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/c23-printf-1.c
// tags: portable needs-libc c99
// c-note: dg-do compile, -std=c23 -pedantic -Wformat: the test checks
// acceptance/warnings for the C23 printf features %b/%B (all length
// modifiers, flags, %*.* width/precision, the %L/%q extensions) and the
// %w8/%w16/%w32/%w64/%wf8/%wf16/%wf32/%wf64 width forms for each valid
// conversion, plus dg-warnings for %wN with bad conversions (a,A,c,e,E,f,F,
// g,G,p,s). SafeC has no format checking and no preprocessor, so
// #include "format.h" is resolved by hand: uintmax_t/unsigned_ptrdiff_t
// have no SafeC primitive (only the c_* types and usize/isize exist), so
// uj is c_ulonglong and ut is usize; the int_leastN_t/uint_leastN_t/
// int_fastN_t/uint_fastN_t parameters take their x86-64 widths (least8 ==
// signed/unsigned char, least16 == short, least32 == int, least64 ==
// long long; fast8 == char on this target). Parameters named i32/u32 &c.
// are suffixed v (bare i32 is a type name, E308). printf is declared
// variadic in extern "C"; every format literal goes through a bound str
// var and raw_ptr(s) as ptr const c_char. The %n arguments &x become
// (&x) as ptr T. The checker does not validate format strings against
// variadic arguments, so the warned-about forms type-check as written.
// main is added (the C file is compile-only with no main).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
    var fmt_0: str = "%b %hb %hhb %lb %llb %jb %zb %tb\\n";
    var fmt_1: str = "%*.*llb\\n";
    var fmt_2: str = "%-b\\n";
    var fmt_3: str = "%#b\\n";
    var fmt_4: str = "%08b\\n";
    var fmt_5: str = "%+b\\n";
    var fmt_6: str = "% b\\n";
    var fmt_7: str = "%-08b\\n";
    var fmt_8: str = "%08.5b\\n";
    var fmt_9: str = "%Lb";
    var fmt_10: str = "%qb";
    var fmt_11: str = "%B %hB %hhB %lB %llB %jB %zB %tB\\n";
    var fmt_12: str = "%*.*llB\\n";
    var fmt_13: str = "%-B\\n";
    var fmt_14: str = "%#B\\n";
    var fmt_15: str = "%08B\\n";
    var fmt_16: str = "%+B\\n";
    var fmt_17: str = "% B\\n";
    var fmt_18: str = "%-08B\\n";
    var fmt_19: str = "%08.5B\\n";
    var fmt_20: str = "%LB";
    var fmt_21: str = "%qB";
    var fmt_22: str = "%w8d %w16d %w32d %w64d %wf8d %wf16d %wf32d %wf64d";
    var fmt_23: str = "%w8i %w16i %w32i %w64i %wf8i %wf16i %wf32i %wf64i";
    var fmt_24: str = "%w8b %w16b %w32b %w64b %wf8b %wf16b %wf32b %wf64b";
    var fmt_25: str = "%w8B %w16B %w32B %w64B %wf8B %wf16B %wf32B %wf64B";
    var fmt_26: str = "%w8o %w16o %w32o %w64o %wf8o %wf16o %wf32o %wf64o";
    var fmt_27: str = "%w8u %w16u %w32u %w64u %wf8u %wf16u %wf32u %wf64u";
    var fmt_28: str = "%w8x %w16x %w32x %w64x %wf8x %wf16x %wf32x %wf64x";
    var fmt_29: str = "%w8X %w16X %w32X %w64X %wf8X %wf16X %wf32X %wf64X";
    var fmt_30: str = "%w8n %w16n %w32n %w64n %wf8n %wf16n %wf32n %wf64n";
    var fmt_31: str = "%w8a";
    var fmt_32: str = "%w16a";
    var fmt_33: str = "%w32a";
    var fmt_34: str = "%w64a";
    var fmt_35: str = "%wf8a";
    var fmt_36: str = "%wf16a";
    var fmt_37: str = "%wf32a";
    var fmt_38: str = "%wf64a";
    var fmt_39: str = "%w8A";
    var fmt_40: str = "%w16A";
    var fmt_41: str = "%w32A";
    var fmt_42: str = "%w64A";
    var fmt_43: str = "%wf8A";
    var fmt_44: str = "%wf16A";
    var fmt_45: str = "%wf32A";
    var fmt_46: str = "%wf64A";
    var fmt_47: str = "%w8c";
    var fmt_48: str = "%w16c";
    var fmt_49: str = "%w32c";
    var fmt_50: str = "%w64c";
    var fmt_51: str = "%wf8c";
    var fmt_52: str = "%wf16c";
    var fmt_53: str = "%wf32c";
    var fmt_54: str = "%wf64c";
    var fmt_55: str = "%w8e";
    var fmt_56: str = "%w16e";
    var fmt_57: str = "%w32e";
    var fmt_58: str = "%w64e";
    var fmt_59: str = "%wf8e";
    var fmt_60: str = "%wf16e";
    var fmt_61: str = "%wf32e";
    var fmt_62: str = "%wf64e";
    var fmt_63: str = "%w8E";
    var fmt_64: str = "%w16E";
    var fmt_65: str = "%w32E";
    var fmt_66: str = "%w64E";
    var fmt_67: str = "%wf8E";
    var fmt_68: str = "%wf16E";
    var fmt_69: str = "%wf32E";
    var fmt_70: str = "%wf64E";
    var fmt_71: str = "%w8f";
    var fmt_72: str = "%w16f";
    var fmt_73: str = "%w32f";
    var fmt_74: str = "%w64f";
    var fmt_75: str = "%wf8f";
    var fmt_76: str = "%wf16f";
    var fmt_77: str = "%wf32f";
    var fmt_78: str = "%wf64f";
    var fmt_79: str = "%w8F";
    var fmt_80: str = "%w16F";
    var fmt_81: str = "%w32F";
    var fmt_82: str = "%w64F";
    var fmt_83: str = "%wf8F";
    var fmt_84: str = "%wf16F";
    var fmt_85: str = "%wf32F";
    var fmt_86: str = "%wf64F";
    var fmt_87: str = "%w8g";
    var fmt_88: str = "%w16g";
    var fmt_89: str = "%w32g";
    var fmt_90: str = "%w64g";
    var fmt_91: str = "%wf8g";
    var fmt_92: str = "%wf16g";
    var fmt_93: str = "%wf32g";
    var fmt_94: str = "%wf64g";
    var fmt_95: str = "%w8G";
    var fmt_96: str = "%w16G";
    var fmt_97: str = "%w32G";
    var fmt_98: str = "%w64G";
    var fmt_99: str = "%wf8G";
    var fmt_100: str = "%wf16G";
    var fmt_101: str = "%wf32G";
    var fmt_102: str = "%wf64G";
    var fmt_103: str = "%w8p";
    var fmt_104: str = "%w16p";
    var fmt_105: str = "%w32p";
    var fmt_106: str = "%w64p";
    var fmt_107: str = "%wf8p";
    var fmt_108: str = "%wf16p";
    var fmt_109: str = "%wf32p";
    var fmt_110: str = "%wf64p";
    var fmt_111: str = "%w8s";
    var fmt_112: str = "%w16s";
    var fmt_113: str = "%w32s";
    var fmt_114: str = "%w64s";
    var fmt_115: str = "%wf8s";
    var fmt_116: str = "%wf16s";
    var fmt_117: str = "%wf32s";
    var fmt_118: str = "%wf64s";
fn foo(u: c_uint, us: c_ushort, uc: c_uchar, ul: c_ulong, ull: c_ulonglong, uj: c_ulonglong, z: usize, ut: usize, i8v: c_schar, i16v: c_short, i32v: i32, i64v: c_longlong, u8v: c_uchar, u16v: c_ushort, u32v: c_uint, u64v: c_ulonglong, if8v: c_schar, if16v: c_short, if32v: i32, if64v: c_longlong, uf8v: c_uchar, uf16v: c_ushort, uf32v: c_uint, uf64v: c_ulonglong) -> void {
    var r0: c_int = printf(raw_ptr(fmt_0) as ptr const c_char, u, us, uc, ul, ull, uj, z, ut);
    var r1: c_int = printf(raw_ptr(fmt_1) as ptr const c_char, 1, 2, ull);
    var r2: c_int = printf(raw_ptr(fmt_2) as ptr const c_char, u);
    var r3: c_int = printf(raw_ptr(fmt_3) as ptr const c_char, u);
    var r4: c_int = printf(raw_ptr(fmt_4) as ptr const c_char, u);
    var r5: c_int = printf(raw_ptr(fmt_5) as ptr const c_char, u);
    var r6: c_int = printf(raw_ptr(fmt_6) as ptr const c_char, u);
    var r7: c_int = printf(raw_ptr(fmt_7) as ptr const c_char, u);
    var r8: c_int = printf(raw_ptr(fmt_8) as ptr const c_char, u);
    var r9: c_int = printf(raw_ptr(fmt_9) as ptr const c_char, ull);
    var r10: c_int = printf(raw_ptr(fmt_10) as ptr const c_char, ull);
    var r11: c_int = printf(raw_ptr(fmt_11) as ptr const c_char, u, us, uc, ul, ull, uj, z, ut);
    var r12: c_int = printf(raw_ptr(fmt_12) as ptr const c_char, 1, 2, ull);
    var r13: c_int = printf(raw_ptr(fmt_13) as ptr const c_char, u);
    var r14: c_int = printf(raw_ptr(fmt_14) as ptr const c_char, u);
    var r15: c_int = printf(raw_ptr(fmt_15) as ptr const c_char, u);
    var r16: c_int = printf(raw_ptr(fmt_16) as ptr const c_char, u);
    var r17: c_int = printf(raw_ptr(fmt_17) as ptr const c_char, u);
    var r18: c_int = printf(raw_ptr(fmt_18) as ptr const c_char, u);
    var r19: c_int = printf(raw_ptr(fmt_19) as ptr const c_char, u);
    var r20: c_int = printf(raw_ptr(fmt_20) as ptr const c_char, ull);
    var r21: c_int = printf(raw_ptr(fmt_21) as ptr const c_char, ull);
    var r22: c_int = printf(raw_ptr(fmt_22) as ptr const c_char, i8v, i16v, i32v, i64v, if8v, if16v, if32v, if64v);
    var r23: c_int = printf(raw_ptr(fmt_23) as ptr const c_char, i8v, i16v, i32v, i64v, if8v, if16v, if32v, if64v);
    var r24: c_int = printf(raw_ptr(fmt_24) as ptr const c_char, u8v, u16v, u32v, u64v, uf8v, uf16v, uf32v, uf64v);
    var r25: c_int = printf(raw_ptr(fmt_25) as ptr const c_char, u8v, u16v, u32v, u64v, uf8v, uf16v, uf32v, uf64v);
    var r26: c_int = printf(raw_ptr(fmt_26) as ptr const c_char, u8v, u16v, u32v, u64v, uf8v, uf16v, uf32v, uf64v);
    var r27: c_int = printf(raw_ptr(fmt_27) as ptr const c_char, u8v, u16v, u32v, u64v, uf8v, uf16v, uf32v, uf64v);
    var r28: c_int = printf(raw_ptr(fmt_28) as ptr const c_char, u8v, u16v, u32v, u64v, uf8v, uf16v, uf32v, uf64v);
    var r29: c_int = printf(raw_ptr(fmt_29) as ptr const c_char, u8v, u16v, u32v, u64v, uf8v, uf16v, uf32v, uf64v);
    var r30: c_int = printf(raw_ptr(fmt_30) as ptr const c_char, (&i8v) as ptr c_schar, (&i16v) as ptr c_short, (&i32v) as ptr i32, (&i64v) as ptr c_longlong, (&if8v) as ptr c_schar, (&if16v) as ptr c_short, (&if32v) as ptr i32, (&if64v) as ptr c_longlong);
    var r31: c_int = printf(raw_ptr(fmt_31) as ptr const c_char, i8v);
    var r32: c_int = printf(raw_ptr(fmt_32) as ptr const c_char, i16v);
    var r33: c_int = printf(raw_ptr(fmt_33) as ptr const c_char, i32v);
    var r34: c_int = printf(raw_ptr(fmt_34) as ptr const c_char, i64v);
    var r35: c_int = printf(raw_ptr(fmt_35) as ptr const c_char, if8v);
    var r36: c_int = printf(raw_ptr(fmt_36) as ptr const c_char, if16v);
    var r37: c_int = printf(raw_ptr(fmt_37) as ptr const c_char, if32v);
    var r38: c_int = printf(raw_ptr(fmt_38) as ptr const c_char, if64v);
    var r39: c_int = printf(raw_ptr(fmt_39) as ptr const c_char, i8v);
    var r40: c_int = printf(raw_ptr(fmt_40) as ptr const c_char, i16v);
    var r41: c_int = printf(raw_ptr(fmt_41) as ptr const c_char, i32v);
    var r42: c_int = printf(raw_ptr(fmt_42) as ptr const c_char, i64v);
    var r43: c_int = printf(raw_ptr(fmt_43) as ptr const c_char, if8v);
    var r44: c_int = printf(raw_ptr(fmt_44) as ptr const c_char, if16v);
    var r45: c_int = printf(raw_ptr(fmt_45) as ptr const c_char, if32v);
    var r46: c_int = printf(raw_ptr(fmt_46) as ptr const c_char, if64v);
    var r47: c_int = printf(raw_ptr(fmt_47) as ptr const c_char, i8v);
    var r48: c_int = printf(raw_ptr(fmt_48) as ptr const c_char, i16v);
    var r49: c_int = printf(raw_ptr(fmt_49) as ptr const c_char, i32v);
    var r50: c_int = printf(raw_ptr(fmt_50) as ptr const c_char, i64v);
    var r51: c_int = printf(raw_ptr(fmt_51) as ptr const c_char, if8v);
    var r52: c_int = printf(raw_ptr(fmt_52) as ptr const c_char, if16v);
    var r53: c_int = printf(raw_ptr(fmt_53) as ptr const c_char, if32v);
    var r54: c_int = printf(raw_ptr(fmt_54) as ptr const c_char, if64v);
    var r55: c_int = printf(raw_ptr(fmt_55) as ptr const c_char, i8v);
    var r56: c_int = printf(raw_ptr(fmt_56) as ptr const c_char, i16v);
    var r57: c_int = printf(raw_ptr(fmt_57) as ptr const c_char, i32v);
    var r58: c_int = printf(raw_ptr(fmt_58) as ptr const c_char, i64v);
    var r59: c_int = printf(raw_ptr(fmt_59) as ptr const c_char, if8v);
    var r60: c_int = printf(raw_ptr(fmt_60) as ptr const c_char, if16v);
    var r61: c_int = printf(raw_ptr(fmt_61) as ptr const c_char, if32v);
    var r62: c_int = printf(raw_ptr(fmt_62) as ptr const c_char, if64v);
    var r63: c_int = printf(raw_ptr(fmt_63) as ptr const c_char, i8v);
    var r64: c_int = printf(raw_ptr(fmt_64) as ptr const c_char, i16v);
    var r65: c_int = printf(raw_ptr(fmt_65) as ptr const c_char, i32v);
    var r66: c_int = printf(raw_ptr(fmt_66) as ptr const c_char, i64v);
    var r67: c_int = printf(raw_ptr(fmt_67) as ptr const c_char, if8v);
    var r68: c_int = printf(raw_ptr(fmt_68) as ptr const c_char, if16v);
    var r69: c_int = printf(raw_ptr(fmt_69) as ptr const c_char, if32v);
    var r70: c_int = printf(raw_ptr(fmt_70) as ptr const c_char, if64v);
    var r71: c_int = printf(raw_ptr(fmt_71) as ptr const c_char, i8v);
    var r72: c_int = printf(raw_ptr(fmt_72) as ptr const c_char, i16v);
    var r73: c_int = printf(raw_ptr(fmt_73) as ptr const c_char, i32v);
    var r74: c_int = printf(raw_ptr(fmt_74) as ptr const c_char, i64v);
    var r75: c_int = printf(raw_ptr(fmt_75) as ptr const c_char, if8v);
    var r76: c_int = printf(raw_ptr(fmt_76) as ptr const c_char, if16v);
    var r77: c_int = printf(raw_ptr(fmt_77) as ptr const c_char, if32v);
    var r78: c_int = printf(raw_ptr(fmt_78) as ptr const c_char, if64v);
    var r79: c_int = printf(raw_ptr(fmt_79) as ptr const c_char, i8v);
    var r80: c_int = printf(raw_ptr(fmt_80) as ptr const c_char, i16v);
    var r81: c_int = printf(raw_ptr(fmt_81) as ptr const c_char, i32v);
    var r82: c_int = printf(raw_ptr(fmt_82) as ptr const c_char, i64v);
    var r83: c_int = printf(raw_ptr(fmt_83) as ptr const c_char, if8v);
    var r84: c_int = printf(raw_ptr(fmt_84) as ptr const c_char, if16v);
    var r85: c_int = printf(raw_ptr(fmt_85) as ptr const c_char, if32v);
    var r86: c_int = printf(raw_ptr(fmt_86) as ptr const c_char, if64v);
    var r87: c_int = printf(raw_ptr(fmt_87) as ptr const c_char, i8v);
    var r88: c_int = printf(raw_ptr(fmt_88) as ptr const c_char, i16v);
    var r89: c_int = printf(raw_ptr(fmt_89) as ptr const c_char, i32v);
    var r90: c_int = printf(raw_ptr(fmt_90) as ptr const c_char, i64v);
    var r91: c_int = printf(raw_ptr(fmt_91) as ptr const c_char, if8v);
    var r92: c_int = printf(raw_ptr(fmt_92) as ptr const c_char, if16v);
    var r93: c_int = printf(raw_ptr(fmt_93) as ptr const c_char, if32v);
    var r94: c_int = printf(raw_ptr(fmt_94) as ptr const c_char, if64v);
    var r95: c_int = printf(raw_ptr(fmt_95) as ptr const c_char, i8v);
    var r96: c_int = printf(raw_ptr(fmt_96) as ptr const c_char, i16v);
    var r97: c_int = printf(raw_ptr(fmt_97) as ptr const c_char, i32v);
    var r98: c_int = printf(raw_ptr(fmt_98) as ptr const c_char, i64v);
    var r99: c_int = printf(raw_ptr(fmt_99) as ptr const c_char, if8v);
    var r100: c_int = printf(raw_ptr(fmt_100) as ptr const c_char, if16v);
    var r101: c_int = printf(raw_ptr(fmt_101) as ptr const c_char, if32v);
    var r102: c_int = printf(raw_ptr(fmt_102) as ptr const c_char, if64v);
    var r103: c_int = printf(raw_ptr(fmt_103) as ptr const c_char, i8v);
    var r104: c_int = printf(raw_ptr(fmt_104) as ptr const c_char, i16v);
    var r105: c_int = printf(raw_ptr(fmt_105) as ptr const c_char, i32v);
    var r106: c_int = printf(raw_ptr(fmt_106) as ptr const c_char, i64v);
    var r107: c_int = printf(raw_ptr(fmt_107) as ptr const c_char, if8v);
    var r108: c_int = printf(raw_ptr(fmt_108) as ptr const c_char, if16v);
    var r109: c_int = printf(raw_ptr(fmt_109) as ptr const c_char, if32v);
    var r110: c_int = printf(raw_ptr(fmt_110) as ptr const c_char, if64v);
    var r111: c_int = printf(raw_ptr(fmt_111) as ptr const c_char, i8v);
    var r112: c_int = printf(raw_ptr(fmt_112) as ptr const c_char, i16v);
    var r113: c_int = printf(raw_ptr(fmt_113) as ptr const c_char, i32v);
    var r114: c_int = printf(raw_ptr(fmt_114) as ptr const c_char, i64v);
    var r115: c_int = printf(raw_ptr(fmt_115) as ptr const c_char, if8v);
    var r116: c_int = printf(raw_ptr(fmt_116) as ptr const c_char, if16v);
    var r117: c_int = printf(raw_ptr(fmt_117) as ptr const c_char, if32v);
    var r118: c_int = printf(raw_ptr(fmt_118) as ptr const c_char, if64v);
    return;
}
fn main() -> i32 {
    return 0;
}
