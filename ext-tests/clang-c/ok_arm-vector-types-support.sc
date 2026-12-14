// source: refs/rust/src/llvm-project/clang/test/Sema/arm-vector-types-support.c
// tags: sema
// review: ok
// c-note: upstream expects errors for all three typedefs: on the
// armv8.1m.main (-verify) run the neon_vector_type/neon_polyvector_type
// M-profile errors, and on the aarch64 runs (-verify=sve-type) the
// arm_sve_vector_bits missing-'sve' error. SafeC has no vector types or
// attributes, so each typedef becomes an array type with the same element
// type and count: int32x2_t is [2]i32, poly8x16_t is [16]c_uchar, and
// nosveflag (a void typedef carrying arm_sve_vector_bits(256)) becomes
// [1]i32 because a void alias cannot be named as a value type. The invalid
// declarations are thus made well formed (ok_ contract). The C test has no
// main, so one is added that touches one element of each shape.
type int32x2_t = [2]i32;
type poly8x16_t = [16]c_uchar;
type nosveflag = [1]i32;

fn main() -> i32 {
    var a: int32x2_t = [0, ..];
    var b: poly8x16_t = [0, ..];
    var c: nosveflag = [0, ..];
    return a[0] + (b[0] as i32) + c[0];
}
