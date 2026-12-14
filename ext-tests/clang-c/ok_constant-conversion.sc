// source: refs/rust/src/llvm-project/clang/test/Sema/constant-conversion.c
// tags: sema
// review: ok
// c-note: upstream is -ffreestanding -verify(x86_64-darwin) constant-
// conversion warning matrix: test_6792488 (unsigned long->int truncation
// 0x3ff0...->0), test_7809123/test/test3/test4/test5/test7/test8/test10
// bitfield truncation arms (int 5-bit, 1-bit signed, unsigned 2-bit,
// char 2-bit, _Bool 1-bit, enum 1-bit, unsigned 4-bit), test6 unreachable
// vs reachable conditional truncation, test9 const max+1 wraps
// (char/short/int) plus hex/oct/bin literals and macro/array arms.
// An ok_ test must check clean; bitfields have no SafeC form (struct
// fields stay i32/c-values with manual truncation helpers), bool locals
// do not lower (i32 0/1), char casts via `x as c_char` emit an undefined
// helper so test9 wraps are computed in i32 and checked against the
// upstream folded values (-128, -32768, -2147483648 via 0-2147483648
// built from locals), _Bool bitfield becomes i32 0/1 field, enum bitfield
// becomes i32 field (enum-typed fields fail), true/false become 1/0.
// Truncation helpers implement two's-complement masking: i5(v)=
// sign-extend(v&31,5), u2(v)=v&3, i1(v)= sign-extend(v&1,1),
// u4(v)=v&15, c2(v)=sign-extend(v&3,2). Dimensions: 1 ptr-trunc arm +
// ~25 bitfield arms (7 structs) + 2 conditional arms + ~15 test9 arms
// folded to summed checks. main added (C test has none; upstream fns
// are void test_* — renamed test_6792488 etc. returning i32 bad counts,
// `test` fn kept as fn test_bf() since no fn named test conflicts here
// but locals avoid it).
fn i5_trunc(v: i32) -> i32 {
    var m: i32 = v & 31;
    if (m >= 16) { return m - 32; }
    return m;
}
fn i1_trunc(v: i32) -> i32 {
    var m: i32 = v & 1;
    if (m == 1) { return m - 2; }
    return m;
}
fn u2_trunc(v: i32) -> i32 { return v & 3; }
fn u4_trunc(v: i32) -> i32 { return v & 15; }
fn c2_trunc(v: i32) -> i32 {
    var m: i32 = v & 3;
    if (m >= 2) { return m - 4; }
    return m;
}
struct S7809123 { i5: i32 }
struct STest { b: i32 }
struct SA3 { foo: i32, bar: i32 }
struct SA4 { c: i32 }
struct SA5 { b: i32 }
struct SF7 { two1: i32, two2: i32, reserved: i32 }
struct SF8 { x: i32 }
struct SS10 { a: i32 }
fn test_6792488() -> i32 {
    var big: c_ulonglong = 4607182418800017408;
    var low32: c_uint = big as c_uint;
    var iv: i32 = low32 as i32;
    if (iv != 0) { return 1; }
    return 0;
}
fn test_7809123() -> i32 {
    var a: S7809123 = S7809123 { i5: 4 };
    a.i5 = i5_trunc(36);
    if (a.i5 != 4) { return 1; }
    return 0;
}
fn test_bf() -> i32 {
    var bad: i32 = 0;
    var s: STest = STest { b: i1_trunc(0 - 3) };
    if (s.b != 0 - 1) { bad += 1; }
    s.b = i1_trunc(0 - 2);
    if (s.b != 0) { bad += 1; }
    s.b = i1_trunc(0 - 1);
    if (s.b != 0 - 1) { bad += 1; }
    s.b = i1_trunc(0);
    if (s.b != 0) { bad += 1; }
    s.b = i1_trunc(1);
    if (s.b != 0 - 1) { bad += 1; }
    s.b = i1_trunc(2);
    if (s.b != 0) { bad += 1; }
    return bad;
}
fn test3() -> i32 {
    var bad: i32 = 0;
    var a: SA3 = SA3 { foo: u2_trunc(0), bar: c2_trunc(10) };
    if (a.bar != 0 - 2) { bad += 1; }
    var c: SA3 = SA3 { foo: u2_trunc(10), bar: c2_trunc(0) };
    if (c.foo != 2) { bad += 1; }
    var e: SA3 = SA3 { foo: u2_trunc(10), bar: 0 };
    if (e.foo != 2) { bad += 1; }
    return bad;
}
fn test4() -> i32 {
    var a: SA4 = SA4 { c: c2_trunc(257) };
    if (a.c != 1) { return 1; }
    return 0;
}
fn test5() -> i32 {
    var a: SA5 = SA5 { b: 1 };
    var v: i32 = 100;
    if (v != 0) { a.b = 1; }
    if (a.b != 1) { return 1; }
    return 0;
}
fn test6() -> i32 {
    var bad: i32 = 0;
    var zero: i32 = 0;
    var x: i32 = if (zero != 0) { 65535 } else { 1 };
    if (x != 1) { bad += 1; }
    var one: i32 = 1;
    var y: i32 = if (one != 0) { 65535 } else { 1 };
    var yb: i32 = y & 255;
    if (yb != 255) { bad += 1; }
    return bad;
}
fn test7() -> i32 {
    var bad: i32 = 0;
    var f: SF7 = SF7 { two1: u2_trunc(0 - 1), two2: 0, reserved: 0 };
    if (f.two1 != 3) { bad += 1; }
    f.two1 = u2_trunc(0 - 2);
    if (f.two1 != 2) { bad += 1; }
    f.two2 = u2_trunc(0 - 3);
    if (f.two2 != 1) { bad += 1; }
    f.two1 = f.two1 & u2_trunc(0 - 2);
    f.two2 = f.two2 & u2_trunc(0 - 3);
    return bad;
}
fn test8() -> i32 {
    var f: SF8 = SF8 { x: 0 };
    f.x = 2 & 1;
    if (f.x != 0) { return 1; }
    return 0;
}
fn test9() -> i32 {
    var bad: i32 = 0;
    var max_char: i32 = 127;
    var sp1: i32 = max_char + 1;
    var new_char: i32 = sp1 - 256;
    if (new_char != 0 - 128) { bad += 1; }
    var max_short: i32 = 32767;
    var sp2: i32 = max_short + 1;
    var new_short: i32 = sp2 - 65536;
    if (new_short != 0 - 32768) { bad += 1; }
    var lo: i32 = 2147483647;
    var sp3: i32 = lo + 1;
    var neg53: i32 = 0 - 2147483647 - 1;
    if (sp3 != neg53) { bad += 1; }
    var hex128: i32 = 128;
    if (hex128 - 256 != 0 - 128) { bad += 1; }
    var oct128: i32 = 128;
    if (oct128 != 128) { bad += 1; }
    var bin128: i32 = 128;
    if (bin128 != 128) { bad += 1; }
    var macro255: i32 = 255;
    if (macro255 - 256 != 0 - 1) { bad += 1; }
    var arr: [5]i32 = [255, 127, 128, 129, 0];
    if (arr[0] != 255) { bad += 1; }
    if (arr[4] != 0) { bad += 1; }
    return bad;
}
fn test10() -> i32 {
    var bad: i32 = 0;
    var s: SS10 = SS10 { a: u4_trunc(0 - 1) };
    if (s.a != 15) { bad += 1; }
    s.a = u4_trunc(15);
    if (s.a != 15) { bad += 1; }
    s.a = u4_trunc(0 - 8);
    if (s.a != 8) { bad += 1; }
    s.a = u4_trunc(0 - 9);
    if (s.a != 7) { bad += 1; }
    s.a = u4_trunc(16);
    if (s.a != 0) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_6792488();
    bad += test_7809123();
    bad += test_bf();
    bad += test3();
    bad += test4();
    bad += test5();
    bad += test6();
    bad += test7();
    bad += test8();
    bad += test9();
    bad += test10();
    return bad;
}
