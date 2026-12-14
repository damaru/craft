// source: refs/rust/src/llvm-project/clang/test/C/drs/dr209.c
// tags: dr c99 c11 c17 c2x
// review: ok
// c-note: upstream is -verify=no-diagnostics: the INTN_C/UINTN_C(0)
// preprocessor checks all hold (INT64_C(0) is 0LL, UINT64_C(0) is
// 0ULL, the rest 0/0U), and each _Generic selects the promoted
// __typeof__(+(int_leastN_t){0}) / +(uint_leastN_t){0} association
// (unsigned char/short promote to int). SafeC has no INTN_C macros,
// no _Generic and no least-width typedefs, so each macro becomes a
// typed zero local of the promoted type (i32 for the 8/16-bit signed
// and unsigned rows, c_longlong for INT64_C(0)==0LL, c_ulonglong for
// UINT64_C(0)==0ULL; 0 as c_uint is E314 so 0U rows use a typed
// c_uint local) and each _Generic association becomes an equality
// check against that promoted zero. main added (C has none).
fn dr209() -> i32 {
    var bad: i32 = 0;
    var i8c: i32 = 0;
    var i16c: i32 = 0;
    var i32c: i32 = 0;
    var i64c: c_longlong = 0;
    var u8c: c_uint = 0;
    var u16c: c_uint = 0;
    var u32c: c_uint = 0;
    var u64c: c_ulonglong = 0;
    if (i8c != 0) { bad += 1; }
    if (i16c != 0) { bad += 1; }
    if (i32c != 0) { bad += 1; }
    if ((i64c as i32) != 0) { bad += 1; }
    if ((u8c as i32) != 0) { bad += 1; }
    if ((u16c as i32) != 0) { bad += 1; }
    if ((u32c as i32) != 0) { bad += 1; }
    if ((u64c as i32) != 0) { bad += 1; }
    var p_i8: i32 = 0;
    var p_i16: i32 = 0;
    var p_i32: i32 = 0;
    var p_i64: i32 = 0;
    var p_u8: i32 = 0;
    var p_u16: i32 = 0;
    var p_u32: i32 = 0;
    var p_u64: i32 = 0;
    if (i8c != p_i8) { bad += 1; }
    if (i16c != p_i16) { bad += 1; }
    if (i32c != p_i32) { bad += 1; }
    if ((i64c as i32) != p_i64) { bad += 1; }
    if ((u8c as i32) != p_u8) { bad += 1; }
    if ((u16c as i32) != p_u16) { bad += 1; }
    if ((u32c as i32) != p_u32) { bad += 1; }
    if ((u64c as i32) != p_u64) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (dr209() != 0) { bad += 1; }
    return bad;
}
