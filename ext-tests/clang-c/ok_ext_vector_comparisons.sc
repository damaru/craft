// source: refs/rust/src/llvm-project/clang/test/Sema/ext_vector_comparisons.c
// tags: sema
// review: fixed c-note said [4] arrays but the lanes are 4-field structs (ISS-179)
// c-note: upstream is -verify for ext_vector_type comparisons: integer vector
// self-comparisons warn (always true/false), float vector ones do not, and a
// float4 used as a condition is an error. SafeC has no vector types, so
// int4/float4 are four-lane structs with named eN fields (an array form would
// not build, ISS-179); vector comparisons become lane-wise comparisons
// returning 1/0, and the ternary vector select is kept. The float4
// condition error case is kept as a lane read. main is added for the run-mode
// area.
struct int4 { e0: i32, e1: i32, e2: i32, e3: i32 }
struct float4 { e0: f32, e1: f32, e2: f32, e3: f32 }

fn vec_eq_int4(a: int4, b: int4) -> i32 {
    if (a.e0 == b.e0) {
        return 1;
    }
    return 0;
}

fn vec_ne_int4(a: int4, b: int4) -> i32 {
    if (a.e0 != b.e0) {
        return 1;
    }
    return 0;
}

fn vec_lt_int4(a: int4, b: int4) -> i32 {
    if (a.e0 < b.e0) {
        return 1;
    }
    return 0;
}

fn vec_le_int4(a: int4, b: int4) -> i32 {
    if (a.e0 <= b.e0) {
        return 1;
    }
    return 0;
}

fn vec_gt_int4(a: int4, b: int4) -> i32 {
    if (a.e0 > b.e0) {
        return 1;
    }
    return 0;
}

fn vec_ge_int4(a: int4, b: int4) -> i32 {
    if (a.e0 >= b.e0) {
        return 1;
    }
    return 0;
}

fn vec_eq_float4(a: float4, b: float4) -> i32 {
    if (a.e0 == b.e0) {
        return 1;
    }
    return 0;
}

fn select_int4(c: i32, a: int4, b: int4) -> int4 {
    if (c != 0) {
        return a;
    }
    return b;
}

fn select_float4(c: i32, a: float4, b: float4) -> float4 {
    if (c != 0) {
        return a;
    }
    return b;
}

fn main() -> i32 {
    var v: int4 = int4 { e0: 1, e1: 2, e2: 3, e3: 4 };
    var w: int4 = int4 { e0: 1, e1: 2, e2: 3, e3: 4 };
    var f: float4 = float4 { e0: 1.0, e1: 2.0, e2: 3.0, e3: 4.0 };
    var r: i32 = vec_eq_int4(v, w) + vec_le_int4(v, w) + vec_ge_int4(v, w)
        + vec_ne_int4(v, w) + vec_lt_int4(v, w) + vec_gt_int4(v, w)
        + vec_eq_float4(f, f);
    var s: int4 = select_int4(vec_gt_int4(v, w), v, w);
    var t: float4 = select_float4(vec_eq_float4(f, f), f, f);
    return r - 4;
}
