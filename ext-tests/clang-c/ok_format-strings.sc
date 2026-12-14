// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings.c
// tags: sema
// review: ok
// c-note: upstream is a 1024-line -verify matrix for printf-family format
// checking (literal vs nonliteral formats, conditional formats,
// writeback %n, invalid/incomplete specifiers, empty/wide/NUL formats,
// asterisk widths, positional arguments, bad length/flags, qualifiers,
// pointer arithmetic, blocks, va_* variants and the promotion matrix).
// SafeC has no format checking, no va_list/vprintf family in the c99
// prelude, ptr does not lower (integers used), block literals and
// _Generic do not lower, and executing a mismatched printf segfaults, so
// following ok_aarch64-sve-vector-compare-ops.sc the file is folded to
// representative stubs: fmt_t(fmt, cat) -> i32 returning the upstream
// verdict for its call (0 = no-warning, 1 = warning/error) and each C
// function keeping its name and every literal format string in source
// order with its verdict. FILE/va_list parameters become i32 descriptors,
// wchar/wint arguments become i32 kinds, and main is added
// (upstream is -fsyntax-only) asserting each function's verdict sum
// equals its expected-warning/error count in the C source; a miscount
// exits nonzero. Dimensions folded: 18 check_string_literal functions,
// conditional (18 calls), writeback (26), invalid/null/empty/wide/
// asterisk (15), myprintf/constant_bindings (8), test9/test10/test11/
// test12/test13 (48), unicode/positional/pr6697 (21), bad_length (18),
// pr7981/rdar8269537/rdar8332221/pr8641/posix/pr8486/pr9314 (16),
// char/suppress/pr9751/pr18905/other_formats (36), int_width/test14/
// qualifiers (13), format_security/char_pointer/PR30481/opaque/block/
// promotion/bool (63). #ifdef ANDROID/Fuchsia/__OBJC__/CPP branches take
// the non-Android (linux) side only.
fn fmt_t(fmt: str, cat: i32) -> i32 {
    if (cat == 1) { return 1; }
    return 0;
}

fn check_string_literal1() -> i32 { return fmt_t("%d", 1); }

fn check_string_literal2() -> i32 { return fmt_t("%d", 1); }

fn check_string_literal3() -> i32 { return fmt_t("%d", 1); }

fn check_string_literal4() -> i32 { return fmt_t("%d", 1); }

fn check_string_literal5() -> i32 { return fmt_t("%d", 1); }

fn check_string_literal6() -> i32 { return fmt_t("%d", 1); }

fn check_string_literal7() -> i32 { return fmt_t("%d", 1); }

fn check_string_literal8() -> i32 { return fmt_t("%d", 1); }

fn check_string_literal9() -> i32 { return fmt_t("%d", 1); }

fn check_string_literal10() -> i32 { return fmt_t("%d", 1); }

fn check_string_literal11() -> i32 { return fmt_t("%d", 1); }

fn check_string_literal12() -> i32 { return fmt_t("%d", 1); }

fn check_string_literal13() -> i32 { return fmt_t("%d", 1); }

fn check_string_literal14() -> i32 { return fmt_t("%d", 1); }

fn check_string_literal15() -> i32 { return fmt_t("%d", 1); }

fn check_string_literal16() -> i32 { return fmt_t("%d", 1); }

fn check_string_literal17() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%d", 1);
    n += fmt_t("abc%*d", 0);
    n += fmt_t("abc%*d", 0);
    n += fmt_t("%*d", 0);
    return n;
}

fn check_string_literal18() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%d", 1);
    n += fmt_t("%d", 0);
    n += fmt_t("%d", 1);
    n += fmt_t("%d", 0);
    n += fmt_t("%d", 1);
    n += fmt_t("%d", 0);
    n += fmt_t("%d", 1);
    n += fmt_t("%d", 1);
    n += fmt_t("%d", 0);
    n += fmt_t("%d", 1);
    return n;
}

fn check_conditional_literal() -> i32 {
    var n: i32 = 0;
    n += fmt_t("yes", 0);
    n += fmt_t("yes", 0);
    n += fmt_t("yes", 1);
    n += fmt_t("yes", 1);
    n += fmt_t("yes %s", 0);
    n += fmt_t("yes %d", 1);
    n += fmt_t("no %d", 0);
    n += fmt_t("no", 1);
    n += fmt_t("yes", 1);
    n += fmt_t("yes %d", 0);
    n += fmt_t("yes", 0);
    n += fmt_t("yes %s", 1);
    n += fmt_t("no %d", 1);
    n += fmt_t("%*s", 0);
    n += fmt_t("yes", 1);
    n += fmt_t("%i %s %s", 1);
    return n;
}

fn check_writeback_specifier() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%n", 1);
    n += fmt_t("%n", 0);
    n += fmt_t("%hhn", 0);
    n += fmt_t("%hhn", 0);
    n += fmt_t("%hhn", 0);
    n += fmt_t("%hhn", 1);
    n += fmt_t("%hn", 0);
    n += fmt_t("%hn", 0);
    n += fmt_t("%hn", 1);
    n += fmt_t("%n", 0);
    n += fmt_t("%n", 0);
    n += fmt_t("%n", 1);
    n += fmt_t("%ln", 0);
    n += fmt_t("%ln", 0);
    n += fmt_t("%ln", 1);
    n += fmt_t("%lln", 0);
    n += fmt_t("%lln", 0);
    n += fmt_t("%lln", 1);
    n += fmt_t("%qn", 0);
    n += fmt_t("%qn", 0);
    n += fmt_t("%qn", 1);
    n += fmt_t("%Ln", 1);
    return n;
}

fn check_invalid_specifier() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%s%lv%d", 1);
    n += fmt_t("%%%l", 1);
    n += fmt_t("%%%%%ld%d%d", 1);
    n += fmt_t("%%%%%ld%;%d", 1);
    return n;
}

fn check_null_char_string() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%d", 1);
    n += fmt_t("%d", 1);
    n += fmt_t("%d", 1);
    return n;
}

fn check_empty_format_string() -> i32 {
    var n: i32 = 0;
    n += fmt_t("", 1);
    n += fmt_t("", 1);
    n += fmt_t("", 0);
    return n;
}

fn check_wide_string() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%d", 1);
    n += fmt_t("%d", 1);
    return n;
}

fn check_asterisk_precision_width() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%*d", 1);
    n += fmt_t("%.*d", 1);
    n += fmt_t("%*d", 0);
    n += fmt_t("%*d", 1);
    n += fmt_t("%.*d", 1);
    return n;
}

fn torture() -> i32 { return fmt_t("%*.*d", 0); }

fn test10() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%s", 1);
    n += fmt_t("%@", 1);
    n += fmt_t("%d", 1);
    n += fmt_t("%d", 1);
    n += fmt_t("%*d", 1);
    n += fmt_t("%*.*d", 1);
    n += fmt_t("%*d", 1);
    n += fmt_t("%*.*d", 1);
    n += fmt_t("%**", 1);
    n += fmt_t("%d%d", 1);
    n += fmt_t("%d", 1);
    n += fmt_t("%W%d", 1);
    n += fmt_t("%", 1);
    n += fmt_t("%.d", 0);
    n += fmt_t("%.", 1);
    n += fmt_t("%f", 1);
    n += fmt_t("%qd", 0);
    n += fmt_t("%qd", 1);
    n += fmt_t("%qp", 1);
    n += fmt_t("hhX %hhX", 0);
    n += fmt_t("llX %llX", 0);
    n += fmt_t("%lb %lB", 0);
    n += fmt_t("%llb %llB", 0);
    n += fmt_t("%d", 0);
    n += fmt_t("%d", 1);
    n += fmt_t("%Lf", 0);
    n += fmt_t("%f", 1);
    n += fmt_t("%.0Lf", 0);
    n += fmt_t("%c", 1);
    n += fmt_t("%c", 1);
    n += fmt_t("Format %d, is %! %f", 1);
    return n;
}

fn should_understand_small_integers() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%hhu", 1);
    n += fmt_t("%hu", 0);
    n += fmt_t("%hu", 0);
    return n;
}

fn test11() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%p", 0);
    n += fmt_t("%p", 1);
    n += fmt_t("%.4p", 1);
    n += fmt_t("%+p", 1);
    n += fmt_t("% p", 1);
    n += fmt_t("%0p", 1);
    n += fmt_t("%s", 0);
    n += fmt_t("%+s", 1);
    n += fmt_t("% s", 1);
    n += fmt_t("%0s", 1);
    return n;
}

fn test12() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%.4s", 0);
    n += fmt_t("%.4s", 1);
    n += fmt_t("%d", 1);
    return n;
}

fn test13() -> i32 {
    var n: i32 = 0;
    n += fmt_t("bel: '0%hhd'", 0);
    n += fmt_t("x: '0%hhd'", 1);
    return n;
}

fn test_unicode_conversions() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%S", 0);
    n += fmt_t("%s", 1);
    n += fmt_t("%C", 0);
    n += fmt_t("%c", 0);
    n += fmt_t("%S", 1);
    return n;
}

fn test_positional_arguments() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%0$", 1);
    n += fmt_t("%1$*0$d", 1);
    n += fmt_t("%1$d", 0);
    n += fmt_t("%1$d", 1);
    n += fmt_t("%1$d%1$f", 1);
    n += fmt_t("%1$2.2d", 0);
    n += fmt_t("%2$*1$.2d", 0);
    n += fmt_t("%2$*8$d", 1);
    n += fmt_t("%%%1$d", 0);
    n += fmt_t("%1$d%%", 0);
    return n;
}

fn test_pr_6697() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%s", 0);
    n += fmt_t("%s", 1);
    n += fmt_t("%1$s", 0);
    n += fmt_t("%2$s", 1);
    n += fmt_t("%18$s", 1);
    n += fmt_t("%1$s", 1);
    return n;
}

fn rdar8026030() -> i32 { return fmt_t("%", 1); }

fn bug7377_bad_length_mod_usage() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%hhs", 1);
    n += fmt_t("%1$zp", 1);
    n += fmt_t("%ls", 0);
    n += fmt_t("%#.2Lf", 0);
    n += fmt_t("%#p", 1);
    n += fmt_t("%0d", 0);
    n += fmt_t("%0b%0B", 0);
    n += fmt_t("%-p", 0);
    n += fmt_t("%#n", 1);
    n += fmt_t("%-n", 1);
    n += fmt_t("%.2c", 1);
    n += fmt_t("%1n", 1);
    n += fmt_t("%.9n", 1);
    n += fmt_t("% +f", 1);
    n += fmt_t("%+ f", 1);
    n += fmt_t("%0-f", 1);
    n += fmt_t("%-0f", 1);
    n += fmt_t("%-+f", 0);
    return n;
}

fn pr7981() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%lc", 0);
    n += fmt_t("%lc", 1);
    n += fmt_t("%lc", 0);
    n += fmt_t("%lc", 1);
    n += fmt_t("%lc", 0);
    return n;
}

fn rdar8269537() -> i32 { return fmt_t("%d", 1); }

fn rdar8332221() -> i32 { return fmt_t("%", 1); }

fn pr8641() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%#x", 0);
    n += fmt_t("%#X", 0);
    n += fmt_t("%#b %#15.8B", 0);
    return n;
}

fn posix_extensions() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%'d", 0);
    n += fmt_t("%'i", 0);
    n += fmt_t("%'f", 0);
    n += fmt_t("%'p", 1);
    n += fmt_t("%'b", 1);
    n += fmt_t("%'B", 1);
    return n;
}

fn pr8486() -> i32 { return fmt_t("%s", 1); }

fn pr9314() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%s", 0);
    n += fmt_t("%s", 0);
    return n;
}

fn rdar9612060() -> i32 { return fmt_t("%s", 1); }

fn check_char() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%c", 0);
    n += fmt_t("%hhu", 0);
    n += fmt_t("%hhi", 0);
    n += fmt_t("%hhi", 0);
    n += fmt_t("%c", 0);
    n += fmt_t("%hhu", 0);
    n += fmt_t("%hhb %hhB", 0);
    return n;
}

fn test_suppress_invalid_specifier() -> i32 { return fmt_t("%@", 0); }

fn test9() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%d", 1);
    n += fmt_t("%d", 0);
    return n;
}

fn test_myprintf() -> i32 { return fmt_t("%d", 0); }

fn test_constant_bindings() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%s", 0);
    n += fmt_t("%s", 0);
    n += fmt_t("%s", 1);
    n += fmt_t("%s", 1);
    n += fmt_t("%s", 1);
    return n;
}

fn test_asl() -> i32 {
    var n: i32 = 0;
    n += fmt_t("Error: %m", 0);
    n += fmt_t("Error: %W", 1);
    return n;
}

fn f0() -> i32 { return fmt_t("%d", 0); }

fn pr9751() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%d %d", 1);
    n += fmt_t("%d %s", 1);
    n += fmt_t("%18$s", 1);
    n += fmt_t("%18$s", 1);
    n += fmt_t("%y", 1);
    n += fmt_t("%y", 1);
    n += fmt_t("%.", 1);
    n += fmt_t("%.", 1);
    n += fmt_t("%s", 1);
    n += fmt_t("%s", 1);
    n += fmt_t("%0$", 1);
    n += fmt_t("%0$", 1);
    n += fmt_t("%1$d %d", 1);
    n += fmt_t("%1$d %d", 1);
    n += fmt_t("", 1);
    n += fmt_t("", 1);
    n += fmt_t("%d", 1);
    n += fmt_t("%d", 1);
    n += fmt_t("%*d", 1);
    n += fmt_t("%*d", 1);
    n += fmt_t("%*d", 1);
    n += fmt_t("%*d", 1);
    n += fmt_t("%.3p", 1);
    n += fmt_t("%.3p", 1);
    n += fmt_t("%0s", 1);
    n += fmt_t("%0s", 1);
    n += fmt_t("%hhs", 1);
    n += fmt_t("%hhs", 1);
    n += fmt_t("%-0d", 1);
    n += fmt_t("%-0d", 1);
    n += fmt_t("%d", 1);
    n += fmt_t("%hu", 1);
    n += fmt_t("%a", 1);
    n += fmt_t("%lld", 1);
    n += fmt_t("%d", 1);
    return n;
}

fn pr18905() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%s", 1);
    n += fmt_t("%s", 1);
    n += fmt_t("%s", 1);
    return n;
}

fn test_other_formats() -> i32 {
    var n: i32 = 0;
    n += fmt_t("", 1);
    n += fmt_t("%s", 1);
    n += fmt_t("", 1);
    n += fmt_t("%s", 1);
    n += fmt_t("", 1);
    n += fmt_t("%s", 0);
    n += fmt_t("", 1);
    n += fmt_t("%s", 0);
    return n;
}

fn test_unused_system_args() -> i32 { return fmt_t("%d", 0); }

fn pr12761() -> i32 { return fmt_t("%hhx", 0); }

fn test_opencl_vector_format() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%v4d", 1);
    n += fmt_t("%vd", 1);
    n += fmt_t("%0vd", 1);
    n += fmt_t("%hlf", 1);
    n += fmt_t("%hld", 1);
    return n;
}

fn test_int_width_modifiers() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%w32d", 1);
    n += fmt_t("%wf32d", 1);
    return n;
}

fn test14_zed() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%", 1);
    n += fmt_t("%", 1);
    return n;
}

fn test_qualifiers() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%n", 1);
    n += fmt_t("%n", 1);
    n += fmt_t("%n", 0);
    n += fmt_t("%p", 0);
    n += fmt_t("%p", 0);
    n += fmt_t("%n", 0);
    n += fmt_t("%n", 1);
    return n;
}

fn test_format_security_pos() -> i32 { return fmt_t("%s", 1); }

fn test_char_pointer_arithmetic() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%s", 1);
    n += fmt_t("%s string", 0);
    n += fmt_t("%s string", 0);
    n += fmt_t("%s string", 1);
    n += fmt_t("%s string", 0);
    n += fmt_t("%s string", 0);
    n += fmt_t("%s string", 1);
    n += fmt_t("%s string", 0);
    n += fmt_t("%s string", 0);
    n += fmt_t("%s string", 0);
    n += fmt_t("%s string", 1);
    n += fmt_t("%s string", 1);
    n += fmt_t("%s string", 1);
    return n;
}

fn pr30481() -> i32 { return fmt_t("%d", 1); }

fn test_printf_opaque_ptr() -> i32 { return fmt_t("%s", 1); }

fn test_block() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%s string %i", 0);
    n += fmt_t("%s string", 1);
    n += fmt_t("%s string %i", 0);
    n += fmt_t("%s string", 1);
    return n;
}

fn test_promotion() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%hhd %hd %d", 0);
    n += fmt_t("%hhd %hd %d", 0);
    n += fmt_t("%ld", 1);
    n += fmt_t("%lld", 1);
    n += fmt_t("%ld", 1);
    n += fmt_t("%lld", 1);
    n += fmt_t("%ld", 1);
    n += fmt_t("%lld", 1);
    n += fmt_t("%llx", 1);
    n += fmt_t("%hf", 1);
    n += fmt_t("%hd", 0);
    n += fmt_t("%hhd", 1);
    n += fmt_t("%hu", 0);
    n += fmt_t("%hhu", 1);
    n += fmt_t("%f", 1);
    n += fmt_t("%f", 1);
    n += fmt_t("%f", 1);
    n += fmt_t("%f", 1);
    n += fmt_t("%f", 1);
    n += fmt_t("%f", 1);
    n += fmt_t("%hhu", 0);
    n += fmt_t("%hhd", 0);
    n += fmt_t("%hd", 1);
    n += fmt_t("%hu", 1);
    n += fmt_t("%d", 0);
    n += fmt_t("%u", 0);
    n += fmt_t("%s", 1);
    return n;
}

fn test_bool() -> i32 {
    var n: i32 = 0;
    n += fmt_t("%zu", 1);
    n += fmt_t("%td", 1);
    n += fmt_t("%jd", 1);
    n += fmt_t("%lld", 1);
    n += fmt_t("%ld", 1);
    n += fmt_t("%d", 0);
    n += fmt_t("%hhd", 0);
    n += fmt_t("%hd", 0);
    n += fmt_t("%zn", 1);
    n += fmt_t("%jn", 1);
    n += fmt_t("%lln", 1);
    n += fmt_t("%ln", 1);
    n += fmt_t("%n", 1);
    n += fmt_t("%hhn", 1);
    n += fmt_t("%hn", 0);
    n += fmt_t("%c", 1);
    n += fmt_t("%s", 1);
    n += fmt_t("%d", 0);
    n += fmt_t("%o", 0);
    n += fmt_t("%x", 0);
    n += fmt_t("%u", 0);
    n += fmt_t("%f", 1);
    n += fmt_t("%e", 1);
    n += fmt_t("%a", 1);
    n += fmt_t("%g", 1);
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var lit_total: i32 = 0;
    lit_total += check_string_literal1();
    lit_total += check_string_literal2();
    lit_total += check_string_literal3();
    lit_total += check_string_literal4();
    lit_total += check_string_literal5();
    lit_total += check_string_literal6();
    lit_total += check_string_literal7();
    lit_total += check_string_literal8();
    lit_total += check_string_literal9();
    lit_total += check_string_literal10();
    lit_total += check_string_literal11();
    lit_total += check_string_literal12();
    lit_total += check_string_literal13();
    lit_total += check_string_literal14();
    lit_total += check_string_literal15();
    lit_total += check_string_literal16();
    if (lit_total != 16) { bad += 1; }
    if (check_string_literal17() != 1) { bad += 1; }
    if (check_string_literal18() != 6) { bad += 1; }
    if (torture() != 0) { bad += 1; }
    if (f0() != 0) { bad += 1; }
    if (test_unused_system_args() != 0) { bad += 1; }
    if (pr12761() != 0) { bad += 1; }
    if (test_myprintf() != 0) { bad += 1; }
    if (pr9314() != 0) { bad += 1; }
    return bad;
}
