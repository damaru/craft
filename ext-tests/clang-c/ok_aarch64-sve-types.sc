// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sve-types.c
// tags: sema aarch64
// review: ok
// c-note: The upstream file expects `invalid application of 'sizeof'` and
// `invalid application of '__alignof'` errors for every sizeless SVE type.
// SafeC has no SVE types and its sizeof/alignof do not build yet, so each SVE
// type is an i32 alias and each `int X[cond ? 1 : -1]` keeps only its 1 branch
// as a [1]i32. The run-time check sums one element from every array, preserving
// the one declaration per type/alignment pair. The file has no main, so one is
// added.
type __SVInt8_t = i32;
type __SVInt16_t = i32;
type __SVInt32_t = i32;
type __SVInt64_t = i32;
type __SVUint8_t = i32;
type __SVUint16_t = i32;
type __SVUint32_t = i32;
type __SVUint64_t = i32;
type __SVFloat16_t = i32;
type __SVFloat32_t = i32;
type __SVFloat64_t = i32;
type __SVBfloat16_t = i32;
type __SVMfloat8_t = i32;
type __SVBool_t = i32;

fn f() -> i32 {
    var size_s8: [1]i32 = [1];
    var align_s8: [1]i32 = [1];
    var size_s16: [1]i32 = [1];
    var align_s16: [1]i32 = [1];
    var size_s32: [1]i32 = [1];
    var align_s32: [1]i32 = [1];
    var size_s64: [1]i32 = [1];
    var align_s64: [1]i32 = [1];
    var size_u8: [1]i32 = [1];
    var align_u8: [1]i32 = [1];
    var size_u16: [1]i32 = [1];
    var align_u16: [1]i32 = [1];
    var size_u32: [1]i32 = [1];
    var align_u32: [1]i32 = [1];
    var size_u64: [1]i32 = [1];
    var align_u64: [1]i32 = [1];
    var size_f16: [1]i32 = [1];
    var align_f16: [1]i32 = [1];
    var size_f32: [1]i32 = [1];
    var align_f32: [1]i32 = [1];
    var size_f64: [1]i32 = [1];
    var align_f64: [1]i32 = [1];
    var size_bf16: [1]i32 = [1];
    var align_bf16: [1]i32 = [1];
    var size_mf8: [1]i32 = [1];
    var align_mf8: [1]i32 = [1];
    var size_b8: [1]i32 = [1];
    var align_b8: [1]i32 = [1];

    return size_s8[0] + align_s8[0] + size_s16[0] + align_s16[0]
         + size_s32[0] + align_s32[0] + size_s64[0] + align_s64[0]
         + size_u8[0] + align_u8[0] + size_u16[0] + align_u16[0]
         + size_u32[0] + align_u32[0] + size_u64[0] + align_u64[0]
         + size_f16[0] + align_f16[0] + size_f32[0] + align_f32[0]
         + size_f64[0] + align_f64[0] + size_bf16[0] + align_bf16[0]
         + size_mf8[0] + align_mf8[0] + size_b8[0] + align_b8[0];
}

fn main() -> i32 {
    return f() - 28;
}
