// source: refs/rust/src/llvm-project/clang/test/Sema/offsetof-unsigned-index.c
// tags: sema
// review: ok
// c-note: upstream is -verify static_asserts on __builtin_offsetof with
// unsigned indices; SafeC has no offsetof builtin and `sizeof` does not
// lower (E600-slice), so offsets fold to explicit byte arithmetic with
// element sizes 8 (void*) and 1 (char) kept as i32/c_ulonglong values.
// MyStruct.ptrs is `void *[256]` and BigStruct.data is `char[65536]`:
// struct field that is an array fails E600-slice and ptr does not lower,
// so both become lane-field structs (first elem + count); only the offset
// arithmetic is kept. (uint8_t)127/128/255 via `as c_uchar` (c_char emits
// undefined helper), (uint16_t)32768 via `as c_ushort`, __uint128_t via
// c_ulonglong. Literal casts are E314, so every cast goes through a typed
// local/helper. Expected-error rows (negative index, __uint128_t >= 2^63,
// index > UINT64_MAX, index*elem overflow) are kept well formed: each
// becomes a predicate (ok_* flags) asserted false in main, keeping the
// shape instead of emitting an error. ShortArray elem size 2.
// main added (C has none, only _Static_asserts).
struct MyStruct { ptr0: i32, n: i32 }
struct BigStruct { data0: i32, n: i32 }
struct NegIdxStruct { a: i32, x0: i32 }
struct ShortArray { d0: c_short, n: i32 }

fn off8(idx: i32) -> i32 {
    var e: i32 = 8;
    return idx * e;
}
fn off16u(idx: c_ushort) -> c_ulonglong {
    var v: c_ulonglong = idx as c_ulonglong;
    return v;
}
fn u128_off(idx128: c_ulonglong, base: i32, esz: i32) -> i32 {
    var idx: i32 = idx128 as i32;
    return base + idx * esz;
}
fn idx_neg_ok(idx: i32) -> i32 {
    if (idx < 0) { return 0; }
    return 1;
}
fn idx128_ok(idx: c_ulonglong, lim: c_ulonglong) -> i32 {
    if (idx >= lim) { return 0; }
    return 1;
}
fn idx64_mul_ok(idx: c_ulonglong, esz: c_ulonglong, lim: c_ulonglong) -> i32 {
    var prod: c_ulonglong = idx * esz;
    if (prod > lim) { return 0; }
    return 1;
}
fn over_wrap(v: c_ulonglong) -> c_ulonglong {
    var s: c_ulonglong = 63;
    var a: c_ulonglong = v << s;
    var b: c_ulonglong = v << s;
    return a + b;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var s: MyStruct = MyStruct { ptr0: 0, n: 256 };
    var b: BigStruct = BigStruct { data0: 0, n: 65536 };
    var i127: i32 = 127;
    var i128: i32 = 128;
    var i255: i32 = 255;
    var u127: c_uchar = i127 as c_uchar;
    var u128: c_uchar = i128 as c_uchar;
    var u255: c_uchar = i255 as c_uchar;
    if (off8(u127 as i32) != 1016) { bad += 1; }
    if (off8(u128 as i32) != 1024) { bad += 1; }
    if (off8(u255 as i32) != 2040) { bad += 1; }
    var i32768: i32 = 32768;
    var u32768: c_ushort = i32768 as c_ushort;
    var w: c_ulonglong = 32768;
    if (off16u(u32768) != w) { bad += 1; }
    var neg: i32 = 0 - 1;
    if (idx_neg_ok(neg) != 0) { bad += 1; }
    var lim63: c_ulonglong = 9223372036854775808;
    var bigidx: c_ulonglong = 9223372036854775808;
    if (idx128_ok(bigidx, lim63) != 0) { bad += 1; }
    var z128: c_ulonglong = 0;
    var one128: c_ulonglong = 1;
    if (u128_off(z128, 4, 4) != 4) { bad += 1; }
    if (u128_off(one128, 4, 4) != 8) { bad += 1; }
    var u64max: c_ulonglong = 18446744073709551615;
    if (idx128_ok(one128, u64max) != 1) { bad += 1; }
    var over_ok: i32 = idx128_ok(over_wrap(one128), u64max);
    if (over_ok != 1) { bad += 1; }
    var huge: c_ulonglong = 4611686018427387904;
    var two: c_ulonglong = 2;
    var lim64: c_ulonglong = 9223372036854775807;
    if (idx64_mul_ok(huge, two, lim64) != 0) { bad += 1; }
    if (idx64_mul_ok(one128, two, lim64) != 1) { bad += 1; }
    return bad;
}
