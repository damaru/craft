// q: Q202
// Lane-wise arithmetic on every element kind, comparisons giving `mask(N)`
// and `select`, with the same observable result under `simd = portable` and
// `--target-key=simd=vector_size`.
// xfail: vec method and intrinsic lowering lands in M6c2 (i31) and the build runner still uses the native emitter, which cannot spell vec results
fn add_i(a: vec(i32, 4), b: vec(i32, 4)) -> vec(i32, 4) { return a + b; }
fn add_f(a: vec(f32, 4), b: vec(f32, 4)) -> vec(f32, 4) { return a + b; }
fn add_u(a: vec(u8, 8), b: vec(u8, 8)) -> vec(u8, 8) { return a + b; }
fn add_l(a: vec(i64, 2), b: vec(i64, 2)) -> vec(i64, 2) { return a + b; }
fn cmp_i(a: vec(i32, 4), b: vec(i32, 4)) -> mask(4) { return a < b; }
fn pick(a: vec(i32, 4), b: vec(i32, 4), m: mask(4)) -> vec(i32, 4) {
    return a.select(m, b);
}
fn main() -> i32 {
    var a: vec(i32, 4);
    var b: vec(i32, 4);
    const c: vec(i32, 4) = add_i(a, b);
    const m: mask(4) = cmp_i(a, b);
    const d: vec(i32, 4) = pick(a, c, m);
    if d == a {
        return 1;
    }
    return 0;
}
