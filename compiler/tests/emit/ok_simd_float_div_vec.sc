// q: Q202
// flags: --simd=vector_size --cc-flag=-O2
// Float vector division is one IEEE division per lane with no trap on zero
// and no reassociation; both lowerings give the same lanes.
fn main() -> i32 {
    var z: vec(f32, 8);
    var a: vec(f32, 8) = z.splat(3.0);
    var b: vec(f32, 8) = z.splat(2.0);
    const d: vec(f32, 8) = a / b;
    const da: [8]f32 = d.to_array();
    var i: usize = 0;
    while i < 8 {
        if da[i] != 1.5 { return 1; }
        i = i + 1;
    }
    var neg: vec(f32, 8) = z.splat(-3.0);
    const nd: vec(f32, 8) = neg / b;
    const nda: [8]f32 = nd.to_array();
    if nda[7] != -1.5 { return 2; }
    const q: vec(f32, 8) = z.splat(1.0) / z.splat(0.0);
    const qa: [8]f32 = q.to_array();
    if !(qa[0] > 1e30) { return 3; }
    const nan: vec(f32, 8) = z.splat(0.0) / z.splat(0.0);
    const nana: [8]f32 = nan.to_array();
    if nana[3] == nana[3] { return 4; }
    return 0;
}
