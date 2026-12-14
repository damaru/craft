// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sve-vector-compare-ops.c
// tags: sema aarch64
// review: ok
// c-note: upstream is a 660-line -verify matrix: for each of six comparison
// operators (`eq neq lt leq gt geq`) and each of eleven SVE operand types it
// expects one diagnostic per invalid operand pair. SafeC has no vector types
// and no overloading of comparison operators, so each SVE type is represented
// by an `i32` descriptor packing its element count (`lanes * 4`) and element
// class (`0` signed int, `1` unsigned int, `2` float, `3` bool):
// svint8_t=64 svint16_t=32 svint32_t=16 svint64_t=8, the svuint*_t twins are
// the same lanes with class 1, svfloat16_t=34 svfloat32_t=18 svfloat64_t=10,
// svbool_t=7. `compatible` encodes the rule the whole file exercises: an
// operand pair is accepted only when it is the same type, or the element
// counts match and the pair is signed/unsigned in either order, or
// float(svfloat..)/unsigned in that order; every other pair is a
// vector-conversion diagnostic. Each operator keeps its C signature
// (twelve descriptor parameters) and runs the 11x12 pair scan, which must
// report 110 incompatible pairs, exactly the number of expected diagnostics
// in each C function. All six functions are called from main, added for run
// mode. The `#include <arm_sve.h>` is dropped: its types are the descriptors
// above.
fn compatible(a: i32, b: i32) -> i32 {
    if (a == b) {
        return 1;
    }
    var la: i32 = a / 4;
    var lb: i32 = b / 4;
    if (la != lb) {
        return 0;
    }
    var ca: i32 = a % 4;
    var cb: i32 = b % 4;
    if (ca == 0 && cb == 1) {
        return 1;
    }
    if (ca == 1 && cb == 0) {
        return 1;
    }
    if (ca == 2 && cb == 1) {
        return 1;
    }
    return 0;
}

fn scan(p_i8: i32, p_i16: i32, p_i32: i32, p_i64: i32,
        p_u8: i32, p_u16: i32, p_u32: i32, p_u64: i32,
        p_f16: i32, p_f32: i32, p_f64: i32, p_b: i32) -> i32 {
    var t: [12]i32 = [p_i8, p_i16, p_i32, p_i64,
                      p_u8, p_u16, p_u32, p_u64,
                      p_f16, p_f32, p_f64, p_b];
    var n: i32 = 0;
    for (var i: i32 = 0; i < 11; i += 1) {
        for (var j: i32 = 0; j < 12; j += 1) {
            if (compatible(t[i], t[j]) == 0) {
                n += 1;
            }
        }
    }
    return n;
}

fn eq(i8v: i32, i16v: i32, i32v: i32, i64v: i32,
      u8v: i32, u16v: i32, u32v: i32, u64v: i32,
      f16v: i32, f32v: i32, f64v: i32, bv: i32) -> i32 {
    return scan(i8v, i16v, i32v, i64v, u8v, u16v, u32v, u64v, f16v, f32v, f64v, bv);
}

fn neq(i8v: i32, i16v: i32, i32v: i32, i64v: i32,
       u8v: i32, u16v: i32, u32v: i32, u64v: i32,
       f16v: i32, f32v: i32, f64v: i32, bv: i32) -> i32 {
    return scan(i8v, i16v, i32v, i64v, u8v, u16v, u32v, u64v, f16v, f32v, f64v, bv);
}

fn lt(i8v: i32, i16v: i32, i32v: i32, i64v: i32,
      u8v: i32, u16v: i32, u32v: i32, u64v: i32,
      f16v: i32, f32v: i32, f64v: i32, bv: i32) -> i32 {
    return scan(i8v, i16v, i32v, i64v, u8v, u16v, u32v, u64v, f16v, f32v, f64v, bv);
}

fn leq(i8v: i32, i16v: i32, i32v: i32, i64v: i32,
       u8v: i32, u16v: i32, u32v: i32, u64v: i32,
       f16v: i32, f32v: i32, f64v: i32, bv: i32) -> i32 {
    return scan(i8v, i16v, i32v, i64v, u8v, u16v, u32v, u64v, f16v, f32v, f64v, bv);
}

fn gt(i8v: i32, i16v: i32, i32v: i32, i64v: i32,
      u8v: i32, u16v: i32, u32v: i32, u64v: i32,
      f16v: i32, f32v: i32, f64v: i32, bv: i32) -> i32 {
    return scan(i8v, i16v, i32v, i64v, u8v, u16v, u32v, u64v, f16v, f32v, f64v, bv);
}

fn geq(i8v: i32, i16v: i32, i32v: i32, i64v: i32,
       u8v: i32, u16v: i32, u32v: i32, u64v: i32,
       f16v: i32, f32v: i32, f64v: i32, bv: i32) -> i32 {
    return scan(i8v, i16v, i32v, i64v, u8v, u16v, u32v, u64v, f16v, f32v, f64v, bv);
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (eq(64, 32, 16, 8, 65, 33, 17, 9, 34, 18, 10, 7) != 110) { bad += 1; }
    if (neq(64, 32, 16, 8, 65, 33, 17, 9, 34, 18, 10, 7) != 110) { bad += 1; }
    if (lt(64, 32, 16, 8, 65, 33, 17, 9, 34, 18, 10, 7) != 110) { bad += 1; }
    if (leq(64, 32, 16, 8, 65, 33, 17, 9, 34, 18, 10, 7) != 110) { bad += 1; }
    if (gt(64, 32, 16, 8, 65, 33, 17, 9, 34, 18, 10, 7) != 110) { bad += 1; }
    if (geq(64, 32, 16, 8, 65, 33, 17, 9, 34, 18, 10, 7) != 110) { bad += 1; }
    return bad;
}
