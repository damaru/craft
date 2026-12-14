// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sve-vector-log-ops.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks that __builtin_elementwise_log/log10/log2 reject
// scalable vector arguments. SafeC has no SVE vectors and no such builtins, so
// svfloat32_t becomes a fixed four-lane struct V4 and each builtin becomes an
// elementwise lane map. libm is not linked, so natural log is computed by the
// usual range-reduced atanh series (mlog); log10/log2 divide/scale it. main is
// added because the C test is -fsyntax-only.
struct V4 { x: f32, y: f32, z: f32, w: f32 }

fn mlog(x: f64) -> f64 {
    if (x <= 0.0) { return 0.0; }
    var m: f64 = x;
    var e: i32 = 0;
    while (m >= 2.0) { m = m / 2.0; e += 1; }
    while (m < 1.0) { m = m * 2.0; e -= 1; }
    var t: f64 = (m - 1.0) / (m + 1.0);
    var t2: f64 = t * t;
    var term: f64 = t;
    var sum: f64 = 0.0;
    for (var k: i32 = 1; k < 40; k += 2) {
        sum += term / (k as f64);
        term = term * t2;
    }
    return 2.0 * sum + (e as f64) * 0.6931471805599453;
}

fn mlog10(x: f64) -> f64 { return mlog(x) / 2.302585092994046; }

fn mlog2(x: f64) -> f64 { return mlog(x) * 1.4426950408889634; }

fn vmap(v: V4, f: (f64) -> f64) -> V4 {
    return V4 { x: f(v.x as f64) as f32, y: f(v.y as f64) as f32,
                z: f(v.z as f64) as f32, w: f(v.w as f64) as f32 };
}

fn test_log_vv_i8mf8(v: V4) -> V4 {
    return vmap(v, mlog);
}

fn test_log10_vv_i8mf8(v: V4) -> V4 {
    return vmap(v, mlog10);
}

fn test_log2_vv_i8mf8(v: V4) -> V4 {
    return vmap(v, mlog2);
}

fn main() -> i32 {
    var v: V4 = V4 { x: 1.0, y: 2.0, z: 4.0, w: 8.0 };
    var a: V4 = test_log_vv_i8mf8(v);
    var b: V4 = test_log10_vv_i8mf8(v);
    var c: V4 = test_log2_vv_i8mf8(v);
    if (a.z as i32 != 1) { return 1; }
    if (c.w as i32 != 3) { return 2; }
    return b.y as i32;
}
