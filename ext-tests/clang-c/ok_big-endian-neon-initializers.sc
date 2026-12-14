// source: refs/rust/src/llvm-project/clang/test/Sema/big-endian-neon-initializers.c
// tags: sema
// review: fixed E401 migration: 9 accesses wrapped in the statement form `unsafe { ... }`; var globals `x`, `y`, `z`, ... (+2 more) kept mutable
// c-note: upstream (-triple aarch64_be / armebv7, +neon, -verify) checks
// that scalar NEON vector initializers warn on big-endian targets
// ("vector initializers are not compatible with NEON intrinsics", with a
// note suggesting vld1/vcreate), while the GNU vector_size typedef v4si
// does not warn. SafeC has no vector types or NEON intrinsics, so each
// vector type (int32x4_t [4], int16x4_t [4], int64x2_t [2], float32x2_t
// [2], v4si [4], all i32/f32 based) becomes a SafeC array type holding
// the elements in the order written -- host byte order is little-endian,
// so the big-endian lane-reversal this test diagnoses is not applied;
// the initializers are kept verbatim as array literals and the
// expected-warning is dropped (ok_ cannot keep a warning). main is added
// (C test has none) and checks the elements.
type int32x4_t = [4]i32;
type int16x4_t = [4]i32;
type int64x2_t = [2]i32;
type float32x2_t = [2]f32;
type v4si = [4]i32;

var x: int32x4_t = [1, 2, 3, 4];
var y: int16x4_t = [1, 2, 3, 4];
var z: int64x2_t = [1, 2];
var b: float32x2_t = [1.0, 2.0];
var c: v4si = [1, 2, 3, 4];

fn main() -> i32 {
    var bad: i32 = 0;
    unsafe { if (x[0] != 1) { bad += 1;  }}
    unsafe { if (x[1] != 2) { bad += 1;  }}
    unsafe { if (x[2] != 3) { bad += 1;  }}
    unsafe { if (x[3] != 4) { bad += 1;  }}
    unsafe { if (y[0] + y[1] + y[2] + y[3] != 10) { bad += 1;  }}
    unsafe { if (z[0] + z[1] != 3) { bad += 1;  }}
    unsafe { if (b[0] != 1.0) { bad += 1;  }}
    unsafe { if (b[1] != 2.0) { bad += 1;  }}
    unsafe { if (c[0] + c[1] + c[2] + c[3] != 10) { bad += 1;  }}
    return bad;
}
