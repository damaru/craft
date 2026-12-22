// q: Q202
// mode: compile
// flags: --simd=vector_size --target-key=features=fma --cc-flag=-O2
// `fma` lowers to the target("fma") helper only when the target guarantees
// the feature; the fallback keeps the unfused per-lane order and compiles.
fn main() -> i32 {
    var z: vec(f32, 8);
    const a: vec(f32, 8) = z.splat(2.0);
    const b: vec(f32, 8) = z.splat(3.0);
    const c: vec(f32, 8) = z.splat(4.0);
    const r: vec(f32, 8) = z.fma(a, b, c);
    const ra: [8]f32 = r.to_array();
    if ra[0] > 0.0 { return 0; }
    return 1;
}
