// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/bitfld-1.c
// tags: portable c99 needs-cpp needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat (bug 22421); the test checks
// c-note: printf format handling of bit-field accesses. SafeC structs have
// c-note: no bit-field widths (spec/language.md: a C bit-field member makes
// c-note: the containing type opaque), so struct s is written with plain
// c-note: fields of the declared types (unsigned int -> c_uint, signed int
// c-note: -> i32, unsigned long -> c_ulong, signed long -> c_long, unsigned
// c-note: long long -> c_ulonglong); the widths (:1/:15/:16/:31/:32/:48) are
// c-note: dropped and x stays zero-initialized. #include "format.h" is
// c-note: resolved by hand (printf declared in extern "C" with the c99.sc
// c-note: spelling). The #if guards resolve for this target (int/long are
// c-note: 32/64 bits, __INT_MAX__ > 32767 and __LONG_MAX__ > 2147483647 both
// c-note: true): the __INT_MAX__ block (u31/s31 with %d%u) is kept, and the
// c-note: __LONG_MAX__ branch takes %d%u for u32/s32 (32-bit bit-fields
// c-note: promote to int/unsigned int), dropping the %ld%lu else branch.
// c-note: C's default promotions of bit-fields are spelled with as: %d needs
// c-note: a c_int (u1/u15/u16/u31/u32 cast as c_int) and %u a c_uint
// c-note: (s1/s15/s16/s31/s32 cast as c_uint); the %ld-less u48 cases pass
// c-note: c_ulonglong directly, with the explicit (unsigned long long) cast
// c-note: kept as as c_ulonglong. The checker does not validate format
// c-note: strings against the variadic arguments.
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
struct s {
    u1: c_uint,
    s1: i32,
    u15: c_uint,
    s15: i32,
    u16: c_uint,
    s16: i32,
    u31: c_ulong,
    s31: c_long,
    u32: c_ulong,
    s32: c_long,
    u48: c_ulonglong
}
var x: s = s {};
fn foo() -> void {
    var r1: c_int = printf("%d%u", x.u1 as c_int, x.u1);
    var r2: c_int = printf("%d%u", x.s1, x.s1 as c_uint);
    var r3: c_int = printf("%d%u", x.u15 as c_int, x.u15);
    var r4: c_int = printf("%d%u", x.s15, x.s15 as c_uint);
    var r5: c_int = printf("%d%u", x.u16 as c_int, x.u16);
    var r6: c_int = printf("%d%u", x.s16, x.s16 as c_uint);
    var r7: c_int = printf("%d%u", x.u31 as c_int, x.u31 as c_uint);
    var r8: c_int = printf("%d%u", x.s31 as c_int, x.s31 as c_uint);
    var r9: c_int = printf("%d%u", x.u32 as c_int, x.u32 as c_uint);
    var r10: c_int = printf("%d%u", x.s32 as c_int, x.s32 as c_uint);
    var r11: c_int = printf("%llu", x.u48);
    var r12: c_int = printf("%llu", x.u48 as c_ulonglong);
    return;
}
