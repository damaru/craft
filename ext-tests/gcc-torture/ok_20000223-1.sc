// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000223-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: QUOTE/QUOTE_/check(t) macros are expanded by hand: the type
// c-note: names become str literals passed to the SafeC str parameter typ
// c-note: (C's char const *type, renamed since type is a keyword), and
// c-note: __alignof__(t) becomes alignof(T) cast to i32. long double has no
// c-note: SafeC spelling
// c-note: (spec/language.md 13.3), so struct A's ld field and the long
// c-note: double check use f64; every type is still a power-of-two align.
struct A {
    c: c_char,
    ss: c_short,
    us: c_ushort,
    si: i32,
    ui: c_uint,
    sl: c_long,
    ul: c_ulong,
    sll: c_longlong,
    ull: c_ulonglong,
    f: f32,
    d: f64,
    ld: f64,
    dp: ptr void,
    fp: () -> void,
}
extern "C" {
    fn abort() -> void;
}
fn check(typ: str, align: i32) -> void {
    if ((align & -align) != align) {
        abort();
    }
}
fn main() -> i32 {
    check("void", alignof(void) as i32);
    check("char", alignof(c_char) as i32);
    check("signed short", alignof(c_short) as i32);
    check("unsigned short", alignof(c_ushort) as i32);
    check("signed int", alignof(i32) as i32);
    check("unsigned int", alignof(c_uint) as i32);
    check("signed long", alignof(c_long) as i32);
    check("unsigned long", alignof(c_ulong) as i32);
    check("signed long long", alignof(c_longlong) as i32);
    check("unsigned long long", alignof(c_ulonglong) as i32);
    check("float", alignof(f32) as i32);
    check("double", alignof(f64) as i32);
    check("long double", alignof(f64) as i32);
    check("void *", alignof(ptr void) as i32);
    check("void (*)()", alignof(() -> void) as i32);
    check("struct A", alignof(A) as i32);
    return 0;
}
