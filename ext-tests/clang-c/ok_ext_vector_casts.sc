// source: refs/rust/src/llvm-project/clang/test/Sema/ext_vector_casts.c
// tags: sema
// review: fixed repaired the mangled lane-struct c-note (ISS-179 for the array form)
// c-note: upstream is -verify for ext_vector_type casts: different-size vector
// conversions, vector-to-scalar conversions, pointer casts, and float modulo
// are errors; same-size casts and scalar splats are legal. SafeC has no vector
// types, so float2/float3/float4/int4/short8/bool4 are lane-field structs with
// named eN fields (an array return type emits invalid C, ISS-179); the legal
// splats and same-size bitcasts are kept as lane copies and splat fills, and
// the error conversions are dropped (made well-formed as lane reads). main is
// added for the run-mode area.
struct float2 { e0: f32, e1: f32 }
struct float3 { e0: f32, e1: f32, e2: f32 }
struct float4 { e0: f32, e1: f32, e2: f32, e3: f32 }
struct int4 { e0: i32, e1: i32, e2: i32, e3: i32 }
struct short8 { e0: c_short, e1: c_short, e2: c_short, e3: c_short, e4: c_short, e5: c_short, e6: c_short, e7: c_short }
struct bool4 { e0: i32, e1: i32, e2: i32, e3: i32 }
struct ulong2 { e0: c_ulong, e1: c_ulong }
struct stride4 { e0: usize, e1: usize, e2: usize, e3: usize }

fn splat_f4(v: f32) -> float4 {
    return float4 { e0: v, e1: v, e2: v, e3: v };
}

fn f4_to_i4(v: float4) -> int4 {
    return int4 { e0: v.e0 as i32, e1: v.e1 as i32, e2: v.e2 as i32, e3: v.e3 as i32 };
}

fn i4_to_f4(v: int4) -> float4 {
    return float4 { e0: v.e0 as f32, e1: v.e1 as f32, e2: v.e2 as f32, e3: v.e3 as f32 };
}

fn splat_sh8(v: c_short) -> short8 {
    return short8 { e0: v, e1: v, e2: v, e3: v, e4: v, e5: v, e6: v, e7: v };
}

fn splat_i4(v: i32) -> int4 {
    return int4 { e0: v, e1: v, e2: v, e3: v };
}

fn splat_f2(v: f32) -> float2 {
    return float2 { e0: v, e1: v };
}

fn splat_sh8_from_ll(ll: c_longlong) -> short8 {
    var add: c_short = ll as c_short;
    return splat_sh8(add);
}

fn get_stride4(x: int4, stride: i32) -> stride4 {
    var lo: ulong2 = ulong2 { e0: x.e0 as c_ulong, e1: x.e1 as c_ulong };
    var r: stride4 = stride4 { e0: 0, e1: 0, e2: 0, e3: 0 };
    r.e0 = (lo.e0 * stride as c_ulong) as usize;
    r.e1 = (lo.e1 * stride as c_ulong) as usize;
    return r;
}

fn main() -> i32 {
    var ivec4: int4 = int4 { e0: 1, e1: 2, e2: 3, e3: 4 };
    var bvec4: bool4 = bool4 { e0: 0, e1: 0, e2: 0, e3: 0 };
    var v1: float4 = splat_f4(5.0);
    var v2: float4 = splat_f4(5.0);
    var v3: int4 = f4_to_i4(v1);
    var v4: float4 = i4_to_f4(v3);
    var v5: short8 = splat_sh8_from_ll(5);
    var v6: int4 = splat_i4(5);
    var v7: float2 = splat_f2(1.0);
    var v8: stride4 = get_stride4(ivec4, 16);
    return ((v1.e0 as i32) + v3.e0 + (v4.e0 as i32) + (v5.e0 as i32) + v6.e0 + (v7.e0 as i32) + (v8.e0 as i32) + bvec4.e0 - 0) & 0;
}
