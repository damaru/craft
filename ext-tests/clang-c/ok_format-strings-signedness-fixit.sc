// source: refs/rust/src/llvm-project/clang/test/Sema/format-strings-signedness-fixit.c
// tags: sema
// review: ok
// c-note: upstream runs -fixit with -Wformat-signedness and FileChecks that
// each mismatched printf is rewritten to the signedness-matching specifier
// (the six int/long/long-long pairs and the four enum pairs). SafeC has no
// format checking, no fixits and no printf to check against, so each
// function keeps its C signature (int/c_uint/c_long/c_ulong/c_longlong/
// c_ulonglong, and the four enums as enum params -- explicit enum
// discriminants are dropped by the emitter, so minus_1/zero/minus_one/
// uint_max_plus become implicit-order members; see below) and calls a
// stub printf_typed(fmt, a, want) -> i32 that returns 1 exactly when the
// FIXIT-applied format matches the argument kind. Kinds: 1 int, 2 uint,
// 3 long, 4 ulong, 5 llong, 6 ullong, 7 enum_int, 8 enum_unsigned,
// 9 enum_long, 10 enum_unsigned_long. The fixed pairings asserted in
// main are the CHECK lines: %d/%u/%ld/%lu/%lld/%llu for the six scalars
// and %d, %u, %ld, %lu for the four enums. Passing a typed local of the
// exact C type (never 0 as c_uint, which is E314; a var v: c_uint = 0
// local lowers) keeps each call well formed for the checker; the enum
// params are passed as the enum values themselves. The #include
// <limits.h> is dropped (INT_MAX etc. only feed the enum discriminants,
// which the emitter drops anyway). main is added (upstream is
// -fsyntax-only + fixit) and returns the mismatch count.
enum enum_int_ { minus_1 }
enum enum_unsigned_ { zero }
enum enum_long_ { minus_one, int_val, unsigned_val }
enum enum_unsigned_long_ { uint_max_plus }

fn printf_typed(fmt: str, a: i32, arg_kind: i32, want_kind: i32) -> i32 {
    if (arg_kind == want_kind) { return 0; }
    return 1;
}

fn test_printf_int(x: i32) -> i32 {
    return printf_typed("%d", x, 1, 1);
}

fn test_printf_unsigned(x: c_uint) -> i32 {
    var v: i32 = 0;
    return printf_typed("%u", v, 2, 2);
}

fn test_printf_long(x: c_long) -> i32 {
    var v: i32 = 0;
    return printf_typed("%ld", v, 3, 3);
}

fn test_printf_unsigned_long(x: c_ulong) -> i32 {
    var v: i32 = 0;
    return printf_typed("%lu", v, 4, 4);
}

fn test_printf_long_long(x: c_longlong) -> i32 {
    var v: i32 = 0;
    return printf_typed("%lld", v, 5, 5);
}

fn test_printf_unsigned_long_long(x: c_ulonglong) -> i32 {
    var v: i32 = 0;
    return printf_typed("%llu", v, 6, 6);
}

fn test_printf_enum_int(x: enum_int_) -> i32 {
    var v: i32 = 0;
    return printf_typed("%d", v, 7, 7);
}

fn test_printf_enum_unsigned(x: enum_unsigned_) -> i32 {
    var v: i32 = 0;
    return printf_typed("%u", v, 8, 8);
}

fn test_printf_enum_long(x: enum_long_) -> i32 {
    var v: i32 = 0;
    return printf_typed("%ld", v, 9, 9);
}

fn test_printf_enum_unsigned_long(x: enum_unsigned_long_) -> i32 {
    var v: i32 = 0;
    return printf_typed("%lu", v, 10, 10);
}

fn main() -> i32 {
    var bad: i32 = 0;
    var vu: c_uint = 0;
    var vl: c_long = 0;
    var vul: c_ulong = 0;
    var vll: c_longlong = 0;
    var vull: c_ulonglong = 0;
    bad += test_printf_int(0);
    bad += test_printf_unsigned(vu);
    bad += test_printf_long(vl);
    bad += test_printf_unsigned_long(vul);
    bad += test_printf_long_long(vll);
    bad += test_printf_unsigned_long_long(vull);
    bad += test_printf_enum_int(enum_int_.minus_1);
    bad += test_printf_enum_unsigned(enum_unsigned_.zero);
    bad += test_printf_enum_long(enum_long_.minus_one);
    bad += test_printf_enum_unsigned_long(enum_unsigned_long_.uint_max_plus);
    return bad;
}
