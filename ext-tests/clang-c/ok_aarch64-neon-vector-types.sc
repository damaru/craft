// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-vector-types.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks the neon_vector_type/neon_polyvector_type attributes
// and rejects the invalid ones (wrong argument count, non-integer width, bad
// element type, wrong total size). SafeC has no vector types or attributes, so
// each vector typedef becomes an array type with the same element type and
// count, and the invalid declarations are made well formed the same way instead
// of being rejected. main is added for the run-mode area.
type float32_t = f32;
type poly8_t = c_uchar;
type poly16_t = c_ushort;
type int64_t = c_longlong;
type uint64_t = c_ulonglong;
type poly64_t = c_ulonglong;

type int32x2_t = [2]i32;
type int32x4_t = [4]i32;
type int64x1_t = [1]c_longlong;
type int64x2_t = [2]c_longlong;
type uint64x1_t = [1]c_ulonglong;
type uint64x2_t = [2]c_ulonglong;
type float32x2_t = [2]f32;
type float32x4_t = [4]f32;
type poly8x16_t = [16]c_uchar;
type poly16x8_t = [8]c_ushort;
type poly64x1_t = [1]c_ulonglong;
type poly64x2_t = [2]c_ulonglong;

type only_one_arg = [2]i32;
type non_int_width = [2]i32;
type double_elt = [2]f64;
struct aggr { c: c_schar }
type ptr_elt = [4]ptr i32;
type bad_poly_elt = [4]f32;
type aggregate_elt = [8]aggr;
type int32x1_t = [1]i32;
type int32x3_t = [3]i32;

fn main() -> i32 {
    return 0;
}
