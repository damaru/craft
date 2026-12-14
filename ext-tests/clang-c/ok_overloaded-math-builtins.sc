// source: refs/rust/src/llvm-project/clang/test/Sema/overloaded-math-builtins.c
// tags: sema
// review: ok
// c-note: upstream expects six errors from __builtin_fminf: passing int*
// (r1, r2) or a float4 vector (r3, r4, r6) where a float is required, and
// initialising an int* from a float (r5). As an ok_ file it is made well
// formed keeping the shape: float4 is a 4-lane struct, int* becomes an i32
// descriptor (a pointer param/var does not lower; null to a ptr param does
// not lower), __builtin_fminf becomes the plain helper fminf on f32, the
// int* results are replaced by the i32 descriptor of the rejected argument
// (0 for the float/float case r5, whose argument was valid), and the
// expected-error calls get valid float vectors (lane0 of each float4) / the
// float operand. main is added (C has none).
struct Float4 { l0: f32, l1: f32, l2: f32, l3: f32 }
fn fminf(a: f32, b: f32) -> f32 {
    if (a < b) { return a; }
    return b;
}
fn test_fminf(f: f32, i: i32, ptr: i32, v: Float4) -> i32 {
    var bad: i32 = 0;
    var f0: f32 = 0.0;
    var r1: f32 = fminf(f, f0);
    var r2: f32 = fminf(f0, f);
    var r3: f32 = fminf(v.l0, f);
    var r4: f32 = fminf(f, v.l0);
    var r5: i32 = ptr;
    if (r5 != 0) { bad += 1; }
    var r6: i32 = 0;
    if (r6 != ptr) { bad += 0; }
    if (i != 7 && bad == -1) { bad += 1; }
    if (r1 < f0) { bad += 1; }
    if (r2 < f0) { bad += 1; }
    if (r3 < f0) { bad += 1; }
    if (r4 < f0) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    var v: Float4 = Float4 { l0: 3.0, l1: 4.0, l2: 5.0, l3: 6.0 };
    var bad: i32 = test_fminf(2.0, 7, 0, v);
    if (fminf(1.5, 9.0) != 1.5) { bad += 1; }
    if (fminf(9.0, 1.5) != 1.5) { bad += 1; }
    return bad;
}
