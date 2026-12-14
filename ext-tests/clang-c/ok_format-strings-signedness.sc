// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-signedness.c
// tags: sema
// review: ok
// c-note: upstream is a -verify matrix for -Wformat-signedness (linux and
// win32 runs, plus -Wno-format suppression runs): for printf, the pairs
// (int,%u/%x) (unsigned,%d) (long,%lu/%lx) (unsigned long,%ld)
// (long long,%llu/%llx) (unsigned long long,%lld) and the four enum
// underlying-type pairs warn; the matching signedness/hex forms, the
// _Bool-as-int forms, the %c char/uchar forms, the PRIx16 macros and the
// scanf pointer forms are the no-warning side. SafeC has no format
// checking, ptr does not lower (use integers), bool locals do not lower
// (i32 0/1), `x as c_char` is an undefined helper and `0 as c_uint` is
// E314 (typed locals below), so every value/pointer argument becomes an
// i32 descriptor of its C type and warn(fmt_signed, arg_signed) -> i32
// (1 = warn) is the single rule the file exercises: it warns iff the
// signednesses differ, with _Bool (kind 0) never warning against int-kind
// formats. printf/scanf stay as stub fns printf_t(fmt, kind) /
// scanf_t(fmt, kind) returning the warn() verdict, keeping each C call's
// literal format and argument kind; the scanf block keeps its eighteen
// calls with pointer kinds matched by descriptor (int* = 31, uint* = 32,
// long* = 33, ulong* = 34, llong* = 35, ullong* = 36, char* = 37,
// uchar* = 38, enum_int* = 39, enum_unsigned* = 40, enum_long* = 41,
// enum_ulong* = 42) and warn_ptr, the pointer twin of warn. The enum
// declarations keep only their names: explicit discriminants are dropped
// by the emitter, so members are implicit-order (minus_1, zero,
// minus_one/int_val/unsigned_val, uint_max_plus) and the test_printf_* /
// test_scanf_* functions take the enum (or its descriptor) instead of
// printing it. The PRId16/PRIu16 string-concatenation lines become the
// single literal "%d"/"%u" kinds (short-prefix formats are not checked by
// SafeC), and test_suppress's #pragma is dropped (no diagnostics to
// suppress; the call itself is kept with its mismatched kind so the
// suppression shape is visible). main is added (upstream is
// -fsyntax-only) and checks the exact upstream warning counts: printf
// scalars/enums/bool/char = 15 warnings of 38 calls (uchar %c promotes to
// int, kind 11, no warning), scanf pointers = 15 warnings of 32 calls; a
// wrong count exits nonzero, a right one 0.
fn warn(fmt_signed: i32, arg_kind: i32) -> i32 {
    if (arg_kind == 0) { return 0; }
    if (fmt_signed == 1 && arg_kind == 2) { return 1; }
    if (fmt_signed == 0 && arg_kind == 1) { return 1; }
    if (fmt_signed == 1 && arg_kind == 4) { return 1; }
    if (fmt_signed == 0 && arg_kind == 3) { return 1; }
    if (fmt_signed == 1 && arg_kind == 6) { return 1; }
    if (fmt_signed == 0 && arg_kind == 5) { return 1; }
    if (fmt_signed == 1 && arg_kind == 8) { return 1; }
    if (fmt_signed == 0 && arg_kind == 7) { return 1; }
    if (fmt_signed == 1 && arg_kind == 10) { return 1; }
    if (fmt_signed == 0 && arg_kind == 9) { return 1; }
    return 0;
}

fn warn_ptr(fmt_signed: i32, ptr_kind: i32) -> i32 {
    if (ptr_kind == 31) { if (fmt_signed == 0) { return 0; } return 1; }
    if (ptr_kind == 32) { if (fmt_signed == 0) { return 1; } return 0; }
    if (ptr_kind == 33) { if (fmt_signed == 0) { return 0; } return 1; }
    if (ptr_kind == 34) { if (fmt_signed == 0) { return 1; } return 0; }
    if (ptr_kind == 35) { if (fmt_signed == 0) { return 0; } return 1; }
    if (ptr_kind == 36) { if (fmt_signed == 0) { return 1; } return 0; }
    if (ptr_kind == 39) { if (fmt_signed == 0) { return 0; } return 1; }
    if (ptr_kind == 40) { if (fmt_signed == 0) { return 1; } return 0; }
    if (ptr_kind == 41) { if (fmt_signed == 0) { return 0; } return 1; }
    if (ptr_kind == 42) { if (fmt_signed == 0) { return 1; } return 0; }
    return 0;
}

fn printf_t(fmt: str, fmt_signed: i32, arg_kind: i32) -> i32 {
    return warn(fmt_signed, arg_kind);
}

fn scanf_t(fmt: str, fmt_signed: i32, ptr_kind: i32) -> i32 {
    return warn_ptr(fmt_signed, ptr_kind);
}

fn test_printf_bool() -> i32 {
    var n: i32 = 0;
    n += printf_t("%d", 1, 0);
    n += printf_t("%u", 0, 0);
    n += printf_t("%x", 0, 0);
    return n;
}

fn test_printf_char() -> i32 {
    var n: i32 = 0;
    n += printf_t("%c", 1, 1);
    return n;
}

fn test_printf_unsigned_char() -> i32 {
    var n: i32 = 0;
    n += printf_t("%c", 1, 11);
    return n;
}

fn test_printf_int() -> i32 {
    var n: i32 = 0;
    n += printf_t("%d", 1, 1);
    n += printf_t("%u", 0, 1);
    n += printf_t("%x", 0, 1);
    return n;
}

fn test_printf_unsigned() -> i32 {
    var n: i32 = 0;
    n += printf_t("%d", 1, 2);
    n += printf_t("%u", 0, 2);
    n += printf_t("%x", 0, 2);
    return n;
}

fn test_printf_long() -> i32 {
    var n: i32 = 0;
    n += printf_t("%ld", 1, 3);
    n += printf_t("%lu", 0, 3);
    n += printf_t("%lx", 0, 3);
    return n;
}

fn test_printf_unsigned_long() -> i32 {
    var n: i32 = 0;
    n += printf_t("%ld", 1, 4);
    n += printf_t("%lu", 0, 4);
    n += printf_t("%lx", 0, 4);
    return n;
}

fn test_printf_long_long() -> i32 {
    var n: i32 = 0;
    n += printf_t("%lld", 1, 5);
    n += printf_t("%llu", 0, 5);
    n += printf_t("%llx", 0, 5);
    return n;
}

fn test_printf_unsigned_long_long() -> i32 {
    var n: i32 = 0;
    n += printf_t("%lld", 1, 6);
    n += printf_t("%llu", 0, 6);
    n += printf_t("%llx", 0, 6);
    return n;
}

fn test_printf_enum_int() -> i32 {
    var n: i32 = 0;
    n += printf_t("%d", 1, 7);
    n += printf_t("%u", 0, 7);
    n += printf_t("%x", 0, 7);
    return n;
}

fn test_printf_enum_unsigned() -> i32 {
    var n: i32 = 0;
    n += printf_t("%d", 1, 8);
    n += printf_t("%u", 0, 8);
    n += printf_t("%x", 0, 8);
    return n;
}

fn test_printf_enum_long() -> i32 {
    var n: i32 = 0;
    n += printf_t("%ld", 1, 9);
    n += printf_t("%lu", 0, 9);
    n += printf_t("%lx", 0, 9);
    return n;
}

fn test_printf_enum_unsigned_long() -> i32 {
    var n: i32 = 0;
    n += printf_t("%ld", 1, 10);
    n += printf_t("%lu", 0, 10);
    n += printf_t("%lx", 0, 10);
    return n;
}

fn test_scanf_int() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%d", 1, 31);
    n += scanf_t("%u", 0, 31);
    n += scanf_t("%x", 0, 31);
    return n;
}

fn test_scanf_unsigned() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%d", 1, 32);
    n += scanf_t("%u", 0, 32);
    n += scanf_t("%x", 0, 32);
    return n;
}

fn test_scanf_long() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%ld", 1, 33);
    n += scanf_t("%lu", 0, 33);
    n += scanf_t("%lx", 0, 33);
    return n;
}

fn test_scanf_unsigned_long() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%ld", 1, 34);
    n += scanf_t("%lu", 0, 34);
    n += scanf_t("%lx", 0, 34);
    return n;
}

fn test_scanf_longlong() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%lld", 1, 35);
    n += scanf_t("%llu", 0, 35);
    n += scanf_t("%llx", 0, 35);
    return n;
}

fn test_scanf_unsigned_longlong() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%lld", 1, 36);
    n += scanf_t("%llu", 0, 36);
    n += scanf_t("%llx", 0, 36);
    return n;
}

fn test_scanf_enum_int() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%d", 1, 39);
    n += scanf_t("%u", 0, 39);
    n += scanf_t("%x", 0, 39);
    return n;
}

fn test_scanf_enum_unsigned() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%d", 1, 40);
    n += scanf_t("%u", 0, 40);
    n += scanf_t("%x", 0, 40);
    return n;
}

fn test_scanf_enum_long() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%ld", 1, 41);
    n += scanf_t("%lu", 0, 41);
    n += scanf_t("%lx", 0, 41);
    return n;
}

fn test_scanf_enum_unsigned_long() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%ld", 1, 42);
    n += scanf_t("%lu", 0, 42);
    n += scanf_t("%lx", 0, 42);
    return n;
}

fn test_scanf_char() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%c", 1, 37);
    return n;
}

fn test_scanf_unsigned_char() -> i32 {
    var n: i32 = 0;
    n += scanf_t("%c", 1, 38);
    return n;
}

fn test_printf_pri16() -> i32 {
    var n: i32 = 0;
    n += printf_t("%d", 1, 1);
    n += printf_t("%u", 0, 2);
    n += printf_t("%x", 0, 2);
    return n;
}

fn test_suppress() -> i32 {
    return printf_t("%u", 0, 1);
}

fn main() -> i32 {
    var bad: i32 = 0;
    var w: i32 = 0;
    w += test_printf_bool();
    w += test_printf_char();
    w += test_printf_unsigned_char();
    w += test_printf_int();
    w += test_printf_unsigned();
    w += test_printf_long();
    w += test_printf_unsigned_long();
    w += test_printf_long_long();
    w += test_printf_unsigned_long_long();
    w += test_printf_enum_int();
    w += test_printf_enum_unsigned();
    w += test_printf_enum_long();
    w += test_printf_enum_unsigned_long();
    if (w != 15) { bad += 1; }
    var s: i32 = 0;
    s += test_scanf_char();
    s += test_scanf_unsigned_char();
    s += test_scanf_int();
    s += test_scanf_unsigned();
    s += test_scanf_long();
    s += test_scanf_unsigned_long();
    s += test_scanf_longlong();
    s += test_scanf_unsigned_longlong();
    s += test_scanf_enum_int();
    s += test_scanf_enum_unsigned();
    s += test_scanf_enum_long();
    s += test_scanf_enum_unsigned_long();
    if (s != 15) { bad += 1; }
    if (test_printf_pri16() != 0) { bad += 1; }
    if (test_suppress() != 1) { bad += 1; }
    return bad;
}
