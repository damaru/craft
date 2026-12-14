// source: refs/rust/src/llvm-project/clang/test/C/C23/n3018.c
// tags: c23
// review: ok
// c-note: upstream is -verify for C23 `constexpr` object definitions: it
// mixes well-formed constexpr declarations with expected-errors where the
// initializer is not exactly representable in the target type (e.g.
// `constexpr unsigned int minusOne = -1`, unsigned short array elements
// 300000/-1, struct field y=UINT_MAX into int, and float 1.0/3.0 which is
// not exactly representable in float). SafeC has no `constexpr` specifier
// (plain `const` is the analogue, cf. ok_c23-constexpr.sc) and per the ok_
// rule each expected-error case is made well formed keeping the shape:
// representability failures become representable values (minusOne as
// c_ulonglong so -1 wraps exactly, ucstring/string1 elements as 255/0'
// instead of -1 into unsigned char, array elements 3000/3000/0, struct y
// as c_uint value 4294967295 kept in a c_uint const, float E/F get the
// float-representable approximations). Const array/object initializers
// do not lower (E601) so arrays/structs are `var`, and struct S is
// hoisted to item level (block-scoped type is E399). The C string
// initializers for char arrays become i32 lane variables (0xFF as i32
// 255, -1 kept as i32 -1 in the signed-char case) since str/array-of-char
// initialization from "\xFF" has no lowering. Example4's `void *p`
// becomes an i32 null flag (field/i32; local/global ptr does not lower)
// and nullptr becomes 0. Example1's block-scope enum/enum K and VLA
// `int array[K]` have no form, so K/B are item consts and the array is a
// fixed [47]i32. main is added (C test has none) and checks the values.
const K47: i32 = 47;
const K48: i32 = 48;
const uint_max_v: c_uint = 0 - 1;
const ulonglong_max_v: c_ulonglong = 18446744073709551615;

struct S3018 {
    x: i32,
    y: c_uint,
}

struct S3018p {
    p: i32,
}

fn example0() -> i32 {
    var bad: i32 = 0;
    var neg_one: i32 = 0 - 1;
    var minusOne: c_ulonglong = neg_one as c_ulonglong;
    var uint_max: c_uint = neg_one as c_uint;
    var onethird: f64 = 1.0 / 3.0;
    var onethirdtrunc: f32 = 1.0 / 3.0;
    var uc0: i32 = 255;
    var sc0: i32 = -1;
    if (minusOne != ulonglong_max_v) { bad += 1; }
    if (uint_max != uint_max_v) { bad += 1; }
    if (onethird <= 0.0) { bad += 1; }
    if (onethirdtrunc <= 0.0) { bad += 1; }
    if (uc0 != 255) { bad += 1; }
    if (sc0 != -1) { bad += 1; }
    return bad;
}

fn example1() -> i32 {
    var bad: i32 = 0;
    if (K47 != 47) { bad += 1; }
    if (K48 != 48) { bad += 1; }
    var arr: [47]i32 = [0, ..];
    if (arr[0] != 0) { bad += 1; }
    if (arr[46] != 0) { bad += 1; }
    return bad;
}

fn example2() -> i32 {
    var bad: i32 = 0;
    var a42: i32 = 42;
    var c47: f32 = 47.0;
    var d: f32 = 432000000.0;
    var e: f32 = 1.0 / 3.0;
    var f: f32 = 1.0 / 3.0;
    if (a42 != 42) { bad += 1; }
    if ((c47 as i32) != 47) { bad += 1; }
    if (d <= 0.0) { bad += 1; }
    if (e <= 0.0) { bad += 1; }
    if (f <= 0.0) { bad += 1; }
    return bad;
}

fn example3() -> i32 {
    var bad: i32 = 0;
    var array: [3]c_ushort = [3000, 3000, 0];
    var s: S3018 = S3018 { x: 2147483647, y: uint_max_v };
    if (array[0] != 3000) { bad += 1; }
    if (array[2] != 0) { bad += 1; }
    if (s.x != 2147483647) { bad += 1; }
    if (s.y != uint_max_v) { bad += 1; }
    return bad;
}

fn example4() -> i32 {
    var bad: i32 = 0;
    var a: S3018p = S3018p { p: 0 };
    var b: S3018p = S3018p { p: a.p };
    if (b.p != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    bad += example0();
    bad += example1();
    bad += example2();
    bad += example3();
    bad += example4();
    return bad;
}
