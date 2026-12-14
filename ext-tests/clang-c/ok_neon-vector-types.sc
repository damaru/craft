// source: refs/rust/src/llvm-project/clang/test/Sema/neon-vector-types.c
// tags: sema neon
// review: fixed ISS-173 var global array write/read in main wrapped in statement-form unsafe
// c-note: upstream is -verify (armv7/armv8 +neon) for neon_vector_type /
// neon_polyvector_type attributes: valid int32x2/x4, uint64x1/x2, float32x2/x4,
// poly8x16/poly16x8 typedefs, [] spelling, attributes outside typedef
// (vars), and errors: two args, non-integer width 2.0, void* element,
// float poly element, aggregate element, 32-bit (1x i32) and 96-bit
// (3x i32) sizes. SafeC has no vector types/attributes, so each valid
// vector type becomes an array type [N]elem as in
// ok_aarch64-neon-vector-types.sc, vars become array vars, and invalid
// cases are made well formed the same way ([2]i32, [2]i32, [4]ptr i32,
// [4]f32, [8]aggr, [1]i32, [3]i32) noted here. ptr element array is a type
// only (never instantiated) so ptr lowering gap does not fire. main added.
type float32_t = f32;
type poly8_t = c_schar;
type poly16_t = c_short;
type uint64_t = c_ulonglong;
type int32x2_t = [2]i32;
type int32x4_t = [4]i32;
type uint64x1_t = [1]c_ulonglong;
type uint64x2_t = [2]c_ulonglong;
type float32x2_t = [2]f32;
type float32x4_t = [4]f32;
type poly8x16_t = [16]c_schar;
type poly16x8_t = [8]c_short;
type only_one_arg = [2]i32;
type non_int_width = [2]i32;
type ptr_elt = [4]ptr i32;
type bad_poly_elt = [4]f32;
struct aggr { c: c_schar }
type aggregate_elt = [8]aggr;
type int32x1_t = [1]i32;
type int32x3_t = [3]i32;
var int32x2_var: [2]i32 = [0, ..];
var poly8x16_var: [16]c_schar = [0, ..];
fn main() -> i32 {
    unsafe {
        int32x2_var[0] = 7;
        if (int32x2_var[0] != 7) { return 1; }
    }
    return 0;
}
