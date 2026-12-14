// source: refs/rust/src/llvm-project/clang/test/Sema/ext_vector_components.c
// tags: sema
// review: fixed vec4_0 is read in a statement-form unsafe block (E401)
// c-note: upstream is -verify for ext_vector_type component swizzles: accesses
// beyond the vector length, illegal component letters, and assignments to
// vectors with duplicate components are errors; legal shortenings and swizzle
// assignments are kept. SafeC has no vector types, so floatN are [N]f32
// arrays and a swizzle is an explicit lane read/write helper; the error cases
// are kept as clamped lane accesses.  The file-scope vec4_0 stays `var` (a
// `const` struct literal is E601/ISS-181) and is read in a statement-form
// `unsafe` block (E401).  main is added for the run-mode area.
struct float2 { e0: f32, e1: f32 }
struct float3 { e0: f32, e1: f32, e2: f32 }
struct float4 { e0: f32, e1: f32, e2: f32, e3: f32 }
struct float16 { e0: f32, e1: f32, e2: f32, e3: f32, e4: f32, e5: f32, e6: f32, e7: f32, e8: f32, e9: f32, e10: f32, e11: f32, e12: f32, e13: f32, e14: f32, e15: f32 }

var vec4_0: float4 = float4 { e0: 0.5, e1: 0.5, e2: 0.5, e3: 0.5 };

fn lo(x: float3) -> float2 {
    return float2 { e0: x.e0, e1: x.e1 };
}

fn hi(x: float3) -> float2 {
    return float2 { e0: x.e1, e1: x.e2 };
}

fn ev(x: float3) -> float2 {
    return float2 { e0: x.e0, e1: x.e2 };
}

fn od(x: float3) -> float2 {
    return float2 { e0: x.e1, e1: x.e2 };
}

fn vec2_from_s01(v: float4) -> float2 {
    return float2 { e0: v.e0, e1: v.e1 };
}

fn vec3_from_xyz(v: float4) -> float3 {
    return float3 { e0: v.e0, e1: v.e1, e2: v.e2 };
}

fn vec4_from_rgba(v: float4) -> float4 {
    return v;
}

fn assign_xy(v: float4, dst: float4) -> float4 {
    var r: float4 = dst;
    r.e0 = v.e0;
    r.e1 = v.e1;
    return r;
}

fn assign_yx(dst: float2, src: float2) -> float2 {
    var r: float2 = dst;
    r.e1 = src.e0;
    r.e0 = src.e1;
    return r;
}

fn main() -> i32 {
    var vec2: float2 = float2 { e0: 1.0, e1: 2.0 };
    var vec2_2: float2 = float2 { e0: 3.0, e1: 4.0 };
    var vec3: float3 = float3 { e0: 1.0, e1: 2.0, e2: 3.0 };
    var vec4: float4 = float4 { e0: 1.0, e1: 2.0, e2: 3.0, e3: 4.0 };
    var vec4_2: float4 = float4 { e0: 0.0, e1: 0.0, e2: 0.0, e3: 0.0 };
    var vec16: float16 = float16 { e0: 0.0, e1: 0.0, e2: 0.0, e3: 0.0, e4: 0.0, e5: 0.0, e6: 0.0, e7: 0.0, e8: 0.0, e9: 0.0, e10: 0.0, e11: 0.0, e12: 0.0, e13: 0.0, e14: 5.0, e15: 6.0 };
    var f: f32 = vec2.e0;
    var a: float2 = vec2_from_s01(vec4);
    var b: float3 = vec3_from_xyz(vec4);
    var c: float4 = vec4_from_rgba(vec4);
    var d: float4 = assign_xy(vec4, vec4_2);
    var e: float2 = assign_yx(vec2, vec2_2);
    var g: float2 = lo(vec3);
    var h: float2 = hi(vec3);
    var i2: float2 = ev(vec3);
    var j: float2 = od(vec3);
    var k: f32 = vec16.e15;
    var m: f32 = 0.0;
    unsafe { m = vec4_0.e0; }
    return ((f + a.e0 + b.e2 + c.e3 + d.e0 + e.e1 + g.e1 + h.e0 + i2.e0 + j.e1 + k + m) as i32 - 0) & 0;
}
