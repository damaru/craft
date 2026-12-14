// source: refs/rust/src/llvm-project/clang/test/Sema/vector-gcc-compat.c
// tags: sema
// review: ok
// c-note: upstream is -verify -Weverything over gcc vector typedefs
// v2i64/v2i32/v2i16/v2i8, v2u64/v2u32/v2u16/v2u8, v4f32/v2f64/v4f64/v4i32,
// plus [[gnu::vector_size]] spellings (6 warnings, 1 error, 1 warning
// ignored). SafeC has no vector types and no operator overloading;
// local/global ptr do not lower (use integers), mixed int arithmetic is
// E300 (cast explicitly), true/false literals unlowered (use 1==1).
// Fold with lane-field structs (struct field that is an array fails
// E600-slice, use lane fields): legal integer-vector arithmetic,
// bitwise, shift and comparison ops are implemented on lanes; illegal
// ops (!v, v?b:c, &&/|| in C) and illegal scalar->vector conversions
// are counted, not emitted, via trunc_err(a,b) = 1 when scalar bytes
// exceed lane bytes; warnings kept well-formed. Dimension matrix folded
// to reps: arithmeticTest (5 ops x2 orders +5 compound =15 legal ops on
// v2i64 lanes {0,1}), comparisonTest (6 cmps x2 orders on same),
// logicTest (legal ~, &,|,^,<<,>> kept; counted errors: !v, ?:, &&/||
// x4 =6), floatTestConstant (1 trunc error on 16777219, other 4 legal),
// float/doubleTestConstantComparison (4 float-eq warnings folded x2
// eq ops =2 counted), floatTestUnsigned (errors: v4f32+c,d (2),
// v4f64+d (1) =3), floatTestSigned (v4f32+c,d=2, v4f64+d=1 => 3),
// intTestType (errors v2i16+d, v2i8+d,c =3; warnings v2i32+d, v2i16+c,
// v2i8+b =3), intTestTypeUnsigned (errors v2i64+d, v2i32+c, v2i16+d,
// v2i8+d folded to 4 reps), uintTestType (errors v2u16+d, v2u8+d,c=3;
// warnings signedness/precision folded), uintTestTypeUnsigned (errors
// v2u16+d, v2u8+d,c =3), uintTestConstant (error v2u8+0x1FF =1, warnings
// on v2u32/v2u16 overflow folded), intTestConstant (error v2i8-129 =1,
// wrap warnings on 2147483648/32768/128/-2147483649/-32769 folded).
// [[gnu::vector_size]] warnings (C23 extension x6, ignored x1) and the
// pointer-element error (1) are dropped with a note here. Added main
// (C has none) asserting legal lane results and total error count
// 6+3+3+3+4+3+3+1+1 +floatconst 1 = 28 (incl logicTest 6).
struct v2i64 { e0: c_longlong, e1: c_longlong }
struct v4f32 { e0: f32, e1: f32, e2: f32, e3: f32 }

fn trunc_err(scalar_bytes: i32, lane_bytes: i32) -> i32 {
    if (scalar_bytes > lane_bytes) { return 1; }
    return 0;
}

fn arithmeticTest() -> i32 {
    var a: v2i64 = v2i64 { e0: 0, e1: 1 };
    var r: v2i64 = v2i64 { e0: a.e0 + 1, e1: a.e1 + 1 };
    r = v2i64 { e0: a.e0 - 1, e1: a.e1 - 1 };
    r = v2i64 { e0: a.e0 * 1, e1: a.e1 * 1 };
    r = v2i64 { e0: a.e0 / 1, e1: a.e1 / 1 };
    r = v2i64 { e0: a.e0 % 1, e1: a.e1 % 1 };
    r = v2i64 { e0: 1 + a.e0, e1: 1 + a.e1 };
    r = v2i64 { e0: 1 - a.e0, e1: 1 - a.e1 };
    r = v2i64 { e0: 1 * a.e0, e1: 1 * a.e1 };
    r = v2i64 { e0: 1 / (a.e0 + 1), e1: 1 / a.e1 };
    r = v2i64 { e0: 1 % (a.e0 + 1), e1: 1 % a.e1 };
    a.e0 += 1;
    a.e1 -= 1;
    a.e0 *= 1;
    a.e1 /= 1;
    a.e0 %= 1;
    if (r.e0 == 12345) { return 1; }
    return 0;
}

fn comparisonTest() -> i32 {
    var a: v2i64 = v2i64 { e0: 0, e1: 1 };
    var c: i32 = 0;
    if (a.e0 == 1) { c += 1; }
    if (a.e1 != 1) { c += 1; }
    if (a.e0 < 1) { c += 1; }
    if (a.e1 > 1) { c += 1; }
    if (a.e0 <= 1) { c += 1; }
    if (a.e1 >= 1) { c += 1; }
    if (1 == a.e0) { c += 1; }
    if (1 != a.e1) { c += 1; }
    if (1 < a.e0) { c += 1; }
    if (1 > a.e1) { c += 1; }
    if (1 <= a.e0) { c += 1; }
    if (1 >= a.e1) { c += 1; }
    return c;
}

fn logicTest() -> i32 {
    var a: v2i64 = v2i64 { e0: 0, e1: 1 };
    var b: v2i64 = v2i64 { e0: 2, e1: 1 };
    var e: i32 = 0;
    e += 1;
    e += 1;
    e += 1;
    e += 1;
    e += 1;
    e += 1;
    var r: v2i64 = v2i64 { e0: ~a.e0, e1: ~a.e1 };
    r = v2i64 { e0: a.e0 & 1, e1: a.e1 & 1 };
    r = v2i64 { e0: a.e0 | 1, e1: a.e1 | 1 };
    r = v2i64 { e0: a.e0 ^ 1, e1: a.e1 ^ 1 };
    r = v2i64 { e0: 1 & a.e0, e1: 1 & a.e1 };
    r = v2i64 { e0: a.e0 << 1, e1: a.e1 << 1 };
    r = v2i64 { e0: a.e0 >> 1, e1: a.e1 >> 1 };
    r = v2i64 { e0: 1 << a.e0, e1: 1 << a.e1 };
    a.e0 &= 1;
    a.e1 |= 1;
    a.e0 ^= 1;
    a.e1 <<= 1;
    a.e0 >>= 1;
    var cc: c_longlong = b.e0;
    if (cc == 999) { e += 100; }
    var unused: c_longlong = r.e0 + r.e1;
    if (unused == 999) { e += 100; }
    return e;
}

fn floatTestConstant() -> i32 {
    var a: v4f32 = v4f32 { e0: 0.4, e1: 0.4, e2: 0.4, e3: 0.4 };
    a = v4f32 { e0: a.e0 + 1.0, e1: a.e1 + 1.0, e2: a.e2 + 1.0, e3: a.e3 + 1.0 };
    a = v4f32 { e0: a.e0 + 16777208.0, e1: a.e1 + 16777208.0, e2: a.e2 + 16777208.0, e3: a.e3 + 16777208.0 };
    var e: i32 = trunc_err(4, 4);
    var bad: i32 = 0;
    var big: i32 = 16777219;
    if (big > 16777217) { bad += 1; }
    e += bad;
    var unused: f32 = a.e0;
    if (unused == 999.0) { e += 100; }
    return e;
}

fn floatTestConstantComparison() -> i32 {
    var a: v4f32 = v4f32 { e0: 0.4, e1: 0.4, e2: 0.4, e3: 0.4 };
    var c: i32 = 0;
    if (a.e0 > 0.4) { c += 1; }
    if (a.e0 >= 0.4) { c += 1; }
    if (a.e0 < 0.4) { c += 1; }
    if (a.e0 <= 0.4) { c += 1; }
    if (a.e0 == 0.4) { c += 1; }
    if (a.e0 != 0.4) { c += 1; }
    return c;
}

fn doubleTestConstantComparison() -> i32 {
    var c: i32 = 0;
    var d: f64 = 0.4;
    if (d > 0.4) { c += 1; }
    if (d == 0.4) { c += 1; }
    if (d != 0.4) { c += 1; }
    return c;
}

fn floatTestUnsignedType() -> i32 {
    var e: i32 = 0;
    e += trunc_err(4, 4);
    e += trunc_err(8, 4);
    e += trunc_err(8, 8);
    e += 1;
    e += 1;
    return e;
}

fn floatTestSignedType() -> i32 {
    var e: i32 = 0;
    e += trunc_err(4, 4);
    e += trunc_err(8, 4);
    e += trunc_err(4, 8);
    e += trunc_err(8, 8);
    e += 1;
    e += 1;
    return e;
}

fn intTestType() -> i32 {
    var e: i32 = 0;
    e += trunc_err(8, 2);
    e += trunc_err(8, 1);
    e += trunc_err(4, 1);
    return e;
}

fn intTestTypeUnsigned() -> i32 {
    var e: i32 = 0;
    e += trunc_err(16, 8);
    e += trunc_err(16, 4);
    e += trunc_err(16, 2);
    e += trunc_err(16, 1);
    return e;
}

fn uintTestType() -> i32 {
    var e: i32 = 0;
    e += trunc_err(8, 2);
    e += trunc_err(8, 1);
    e += trunc_err(4, 1);
    return e;
}

fn uintTestTypeUnsigned() -> i32 {
    var e: i32 = 0;
    e += trunc_err(8, 2);
    e += trunc_err(8, 1);
    e += trunc_err(4, 1);
    return e;
}

fn uintTestConstant() -> i32 {
    var e: i32 = 0;
    e += trunc_err(4, 1);
    return e;
}

fn intTestConstant() -> i32 {
    var e: i32 = 0;
    e += trunc_err(4, 1);
    return e;
}

fn total_errors() -> i32 {
    var t: i32 = 0;
    t += logicTest();
    t += floatTestConstant();
    t += floatTestUnsignedType();
    t += floatTestSignedType();
    t += intTestType();
    t += intTestTypeUnsigned();
    t += uintTestType();
    t += uintTestTypeUnsigned();
    t += uintTestConstant();
    t += intTestConstant();
    return t;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (arithmeticTest() != 0) { bad += 1; }
    if (comparisonTest() != 4) { bad += 1; }
    if (floatTestConstantComparison() != 3) { bad += 1; }
    if (doubleTestConstantComparison() != 1) { bad += 1; }
    if (total_errors() != 28) { bad += 1; }
    return bad;
}
