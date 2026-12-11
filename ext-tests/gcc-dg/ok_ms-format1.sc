// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms-format1.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=iso9899:1999 -pedantic -Wformat
// c-note: -Wno-pedantic-ms-format (target mingw only); tests the MS
// c-note: %I32/%I64/%I length modifiers on int, long, long long,
// c-note: size_t and enum arguments. SafeC has no format checking,
// c-note: so the %I forms type-check as written. #include "format.h"
// c-note: is hand-resolved (only printf is used): long -> c_long,
// c-note: long long -> c_longlong, size_t -> usize, enum en1 stays
// c-note: named and the anonymous en2 gets a name; enum values pass
// c-note: to printf as i32 (C's int-compatible enum spelling).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
enum en1 { A = 0, B = 1 }
enum en2 { _A = 0, _B = 1 }
fn foo(i: i32, l: c_long, ll: c_longlong, z: usize, e1: en1, e2: en2) -> void {
    var r1: c_int = printf("%I32d", i);
    var r2: c_int = printf("%I32d", l);
    var r3: c_int = printf("%I32d", e1 as i32);
    var r4: c_int = printf("%I32d", e2 as i32);
    var r5: c_int = printf("%I64x", ll);
    var r6: c_int = printf("%Ix", z);
    return;
}
fn main() -> i32 {
    return 0;
}
