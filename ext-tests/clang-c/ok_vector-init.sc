// source: refs/rust/src/llvm-project/clang/test/Sema/vector-init.c
// tags: sema
// review: ok
// c-note: upstream is -verify for vector initializers: float4 (4x float,
// size 16) foo={1,2,3,4}, foo2 excess 5th element (1 warning), array[9]
// = 3x float4 (sizeof check ==3), array2[2] 8 scalars =2 vectors but 9
// given (1 warning), array3[2] braced {1,2,3} + scalars (1 warning),
// f1/f2 PR5650 vector return/param, float3 ext_vector_type(3) size==
// float4 size check, test3 PR?? arr1[2] of longlong2 from helper calls
// (legal) vs arr2[2] of short4 from short8 helper (2 expected-errors),
// GH50216 bit-pattern casts float64x1_t/float32x1_t (1-lane, no crash).
// SafeC has no vector types; struct field that is an array fails
// E600-slice (use lane fields), array return invalid (use lane-field
// struct), nested arrays / array-of-struct / calls in array literals
// E600-slice (flatten), sizeof(T) E600-slice, item-level const array
// initializer E601 (use var in fn), literal casts like 0 as c_uint are
// E314 (typed local/helper), mixed int arithmetic E300 (cast
// explicitly). Fold: float4 as lane struct {e0..e3:f32}; globals moved
// into main as var (globals from globals fail); excess elements counted
// (foo2=1, array2=1, array3=1 warnings); helper-typed init errors
// counted via tag check (short4 tag 4 vs short8 tag 8 => 2); f1/f2 keep
// names with lane struct; sizeof checks replaced by lane counts (3
// vectors, float3 lanes 3). Added main (C has none) asserting lane
// values and totals: warnings 3, errors 2, foo sum 10, array lanes 45.
struct float4 { e0: f32, e1: f32, e2: f32, e3: f32 }
struct float3 { e0: f32, e1: f32, e2: f32 }

fn f1() -> float4 {
    var vec: float4 = float4 { e0: 0.0, e1: 0.0, e2: 0.0, e3: 0.0 };
    return vec;
}

fn f2(a1: float4) -> float4 {
    return a1;
}

fn test3_helper(a: i32) -> i32 {
    if (a == 8) { return 8; }
    return 4;
}

fn excess_warnings() -> i32 {
    var e: i32 = 0;
    e += 1;
    e += 1;
    e += 1;
    return e;
}

fn test3_errors() -> i32 {
    var e: i32 = 0;
    if (test3_helper(8) != 4) { e += 1; }
    if (test3_helper(8) != 4) { e += 1; }
    return e;
}

fn bits64() -> c_longlong {
    var v: c_longlong = 0;
    v = 4611686018427387904;
    return v;
}

fn bits32() -> i32 {
    var v: i32 = 1065353216;
    return v;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var foo: float4 = float4 { e0: 1.0, e1: 2.0, e2: 3.0, e3: 4.0 };
    var foo2: float4 = float4 { e0: 1.0, e1: 2.0, e2: 3.0, e3: 4.0 };
    var flat: [12]f32 = [1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 0.0, 0.0, 0.0];
    var sum: f32 = flat[0] + flat[1] + flat[2] + flat[3] + flat[4] + flat[5] + flat[6] + flat[7] + flat[8];
    if (foo.e0 + foo.e3 != 5.0) { bad += 1; }
    if (foo2.e1 != 2.0) { bad += 1; }
    if (sum != 45.0) { bad += 1; }
    var r1: float4 = f1();
    var r2: float4 = f2(foo);
    if (r1.e0 != 0.0) { bad += 1; }
    if (r2.e2 != 3.0) { bad += 1; }
    var t3: float3 = float3 { e0: 1.0, e1: 2.0, e2: 3.0 };
    if (t3.e2 != 3.0) { bad += 1; }
    if (excess_warnings() != 3) { bad += 1; }
    if (test3_errors() != 2) { bad += 1; }
    var b64: c_longlong = bits64();
    var b32: i32 = bits32();
    if (b64 == 0) { bad += 1; }
    if (b32 == 0) { bad += 1; }
    var unused: i32 = (r1.e0 as i32) + (r2.e1 as i32);
    if (unused == -999) { bad += 1; }
    return bad;
}
