// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-vector-zve64x-check.c
// tags: sema riscv
// review: ok
// c-note: upstream (-triple riscv64 +zve32x, -verify) expects 20 errors:
// (8,mf8),(16,mf4),(32,mf2),(64,m1) tuples and __rvv_bool64_t require
// 'zve64x' (4 sites per type x 5 types: return type, decl, (void) use,
// return). SafeC has no RVV types and no feature gating, so each type is
// an i32 alias and each function keeps its well-formed shape (local,
// use, return); the ok_ file is well formed as instructed and req()
// encodes the rule as data (1 = zve64x-gated) for kinds 1..5. main added;
// C has none.
type __rvv_int8mf8_t = i32;
type __rvv_int16mf4_t = i32;
type __rvv_int32mf2_t = i32;
type __rvv_int64m1_t = i32;
type __rvv_bool64_t = i32;

fn req(kind: i32) -> i32 {
    if (kind >= 1 && kind <= 5) { return 1; }
    return 0;
}

fn foo8() -> __rvv_int8mf8_t { var x: __rvv_int8mf8_t = 0; return x; }
fn foo16() -> __rvv_int16mf4_t { var x: __rvv_int16mf4_t = 0; return x; }
fn foo32() -> __rvv_int32mf2_t { var x: __rvv_int32mf2_t = 0; return x; }
fn foo64() -> __rvv_int64m1_t { var x: __rvv_int64m1_t = 0; return x; }
fn vbool64() -> __rvv_bool64_t { var x: __rvv_bool64_t = 0; return x; }

fn main() -> i32 {
    var bad: i32 = 0;
    var n: i32 = 0;
    for (var k: i32 = 1; k <= 5; k += 1) {
        if (req(k) == 1) { n += 1; }
    }
    if (n != 5) { bad += 1; }
    if (req(0) != 0) { bad += 1; }
    var sum: i32 = foo8() + foo16() + foo32() + foo64() + vbool64();
    if (sum != 0) { bad += 1; }
    return bad;
}
