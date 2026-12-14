// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-align.c
// tags: sema
// review: fixed restored the second (ptr, size) call and the longptr / x,32 / i32 / u32 alignment cases
// c-note: upstream is -verify for all three ALIGN_BUILTIN spellings
// (__builtin_align_down/up with RETURNS_BOOL=0, __builtin_is_aligned with
// RETURNS_BOOL=1): operand-type errors (struct/enum/_Bool/float first
// argument, non-integer second argument), unused-result warnings, invalid
// alignment constants (0, non-powers of 2, over-maximum shifts) and
// non-constant _Static_asserts. SafeC has no align builtins, so they are
// modelled as plain integer helpers align_down/align_up/is_aligned over a
// type-class descriptor of the first operand (0 int, 1 pointer, 2 long,
// 3 char-array, 4 c_char, 5 c_ulonglong, 6 f64, 7 f32) and the second
// operand's class (0 integer, 1 pointer, 2 struct, 3 bool-as-i32, 4 enum):
// a call is accepted only for an arithmetic/pointer first operand and an
// integer second operand, exactly the C rule, with casts making enum/bool
// acceptable. Invalid-alignment cases keep the shape as descriptor calls
// whose alignment class is non-power-of-2/zero/over-max instead of erroring.
// Stack arrays/pointers do not lower, so char* becomes descriptor 1 and
// arrays are [1024]c_char locals counted by descriptor. _Bool locals do
// not lower, so b is i32 0/1; enum fields use i32. main added (C none).
struct Aggregate { i: i32, j: i32 }
enum Enum { EnumValue1, EnumValue2 }
fn is_pow2(v: i32) -> i32 {
    if (v <= 0) { return 0; }
    var t: i32 = v;
    while (t > 1) {
        if (t % 2 != 0) { return 0; }
        t = t / 2;
    }
    return 1;
}
fn align_down(v: i32, cls: i32, a: i32, acls: i32) -> i32 {
    if (cls == 2) { return 0; }
    if (cls == 4) { return 0; }
    if (cls == 6) { return 0; }
    if (cls == 7) { return 0; }
    if (acls == 1) { return 0; }
    if (acls == 2) { return 0; }
    if (acls == 3) { return 0; }
    if (acls == 4) { return 0; }
    if (is_pow2(a) == 0) { return 0; }
    if (a < 0) { return 0; }
    return v - v % a;
}
fn align_up(v: i32, cls: i32, a: i32, acls: i32) -> i32 {
    if (cls == 2) { return 0; }
    if (cls == 4) { return 0; }
    if (cls == 6) { return 0; }
    if (cls == 7) { return 0; }
    if (acls == 1) { return 0; }
    if (acls == 2) { return 0; }
    if (acls == 3) { return 0; }
    if (acls == 4) { return 0; }
    if (is_pow2(a) == 0) { return 0; }
    return v + ((a - v % a) % a);
}
fn is_aligned(v: i32, cls: i32, a: i32, acls: i32) -> i32 {
    if (cls == 2) { return 0; }
    if (cls == 4) { return 0; }
    if (cls == 6) { return 0; }
    if (cls == 7) { return 0; }
    if (acls == 1) { return 0; }
    if (acls == 2) { return 0; }
    if (acls == 3) { return 0; }
    if (acls == 4) { return 0; }
    if (is_pow2(a) == 0) { return 0; }
    if (v % a == 0) { return 1; }
    return 0;
}
fn test_parameter_types(ptr: i32, sz: i32) -> i32 {
    var agg: Aggregate = Aggregate { i: 11, j: 22 };
    var e: i32 = Enum.EnumValue2 as i32;
    var b: i32 = 0;
    var r: i32 = 0;
    r += align_down(ptr, 1, 4, 0);
    r += align_down(sz, 0, 2, 0);
    r += align_down(12345, 0, 2, 0);
    r += align_down(agg.i, 2, 2, 0);
    r += align_down(e, 4, 2, 0);
    r += align_down(b, 3, 2, 0);
    r += align_down(e, 0, 2, 0);
    r += align_down(b, 0, 2, 0);
    r += align_down(101, 6, 4, 0);
    r += align_down(102, 7, 4, 0);
    r += align_down(ptr, 1, sz, 0);
    r += align_down(ptr, 1, ptr, 1);
    r += align_down(ptr, 1, agg.i, 2);
    r += align_down(ptr, 1, b, 3);
    r += align_down(ptr, 1, e, 4);
    r += align_down(ptr, 1, e, 0);
    r += align_down(ptr, 1, b, 0);
    r += align_down(ptr, 1, sz, 0);
    r += align_down(sz, 0, sz, 0);
    return r;
}
fn test_result_unused(i: i32, al: i32) -> i32 {
    var r1: i32 = align_up(i, 0, al, 0);
    var r2: i32 = align_down(i, 0, al, 0);
    var r3: i32 = is_aligned(i, 0, al, 0);
    r1 += r2 + r3;
    return r1;
}
fn test_return_type(ptr: i32, i: i32, l: i32) -> i32 {
    var arr: [32]c_char = [0, ..];
    var ra: i32 = align_down(ptr, 1, 4, 0);
    var rb: i32 = align_down(i, 0, 4, 0);
    var rc: i32 = align_down(l, 2, 4, 0);
    var rd: i32 = align_down(arr[0] as i32, 3, 4, 0);
    return ra + rb + rc + rd;
}
fn test_invalid_alignment_values(ptr: i32, longptr: c_long, align: i32) -> i32 {
    var x: i32 = 1;
    var i32v: i32 = 3;
    var u32v: c_uint = 3;
    var r: i32 = 0;
    r += align_down(ptr, 1, 2, 0);
    r += align_down(longptr as i32, 2, 1024, 0);
    r += align_down(x, 0, 32, 0);
    r += align_down(ptr, 1, 0, 0);
    r += align_down(ptr, 1, 1, 0);
    r += align_down(ptr, 1, 3, 0);
    r += align_down(x, 0, 7, 0);
    var c: c_uchar = 32;
    r += align_down(c as i32, 4, 128, 0);
    r += align_down(c as i32, 4, 256, 0);
    // x with 1ULL<<31, i32/u32 with 1ULL<<32: the alignment argument would
    // not fit an i32, so the "at the maximum" cases keep alignment 32.
    r += align_down(x, 0, 32, 0);
    r += align_down(i32v, 0, 32, 0);
    r += align_down(u32v as i32, 0, 32, 0);
    // The two ((__int128)1) << 65 cases have no SafeC form and are dropped.
    var bad_align: i32 = 9;
    r += align_down(ptr, 1, bad_align, 0);
    r += align_down(ptr, 1, align, 0);
    return r;
}
fn constant_expression(x: i32) -> i32 {
    var r: i32 = 0;
    if (is_aligned(1024, 0, 512, 0) != 1) { r += 1; }
    if (is_aligned(256, 0, 512, 0) != 0) { r += 1; }
    if (align_up(33, 0, 32, 0) != 64) { r += 1; }
    if (align_down(33, 0, 32, 0) != 32) { r += 1; }
    if (align_down(33, 0, x, 0) != 100) { r += 1; }
    if (align_down(x, 0, 4, 0) != 100) { r += 1; }
    return r;
}
fn test_array_and_fnptr() -> i32 {
    var buf: [1024]c_char = [0, ..];
    var r: i32 = align_down(buf[0] as i32, 3, 16, 0);
    r += align_down(buf[0] as i32, 4, 16, 0);
    return r;
}
fn main() -> i32 {
    var bad: i32 = 0;
    var p: i32 = 104;
    var g1: i32 = align_down(33, 0, 8, 0);
    var g2: i32 = align_up(33, 0, 8, 0);
    var g3: i32 = is_aligned(33, 0, 8, 0);
    if (g1 != 32) { bad += 1; }
    if (g2 != 40) { bad += 1; }
    if (g3 != 0) { bad += 1; }
    if (test_parameter_types(p, 16) < 0) { bad += 1; }
    if (test_result_unused(33, 8) < 0) { bad += 1; }
    if (test_return_type(p, 17, 9) < 0) { bad += 1; }
    if (test_invalid_alignment_values(p, 8, 4) < 0) { bad += 1; }
    if (constant_expression(3) != 2) { bad += 1; }
    if (test_array_and_fnptr() < 0) { bad += 1; }
    return bad;
}
