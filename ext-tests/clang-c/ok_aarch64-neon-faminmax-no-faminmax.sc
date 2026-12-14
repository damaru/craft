// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-faminmax-no-faminmax.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks that the pairwise float min/max neon intrinsics
// require the faminmax target feature (every call is an error without it).
// SafeC has no vector types and no target features, so the float16x4_t etc.
// vectors become f32 scalars and vamin/vamax are the scalar minimum and
// maximum. The calls are kept as the same ten operations. main is added for the
// run-mode area.
fn vamin_f16(a: f32, b: f32) -> f32 {
    if (a < b) {
        return a;
    }
    return b;
}

fn vaminq_f16(a: f32, b: f32) -> f32 {
    return vamin_f16(a, b);
}
fn vamin_f32(a: f32, b: f32) -> f32 {
    return vamin_f16(a, b);
}
fn vaminq_f32(a: f32, b: f32) -> f32 {
    return vamin_f16(a, b);
}
fn vaminq_f64(a: f64, b: f64) -> f64 {
    if (a < b) {
        return a;
    }
    return b;
}

fn vamax_f16(a: f32, b: f32) -> f32 {
    if (a > b) {
        return a;
    }
    return b;
}

fn vamaxq_f16(a: f32, b: f32) -> f32 {
    return vamax_f16(a, b);
}
fn vamax_f32(a: f32, b: f32) -> f32 {
    return vamax_f16(a, b);
}
fn vamaxq_f32(a: f32, b: f32) -> f32 {
    return vamax_f16(a, b);
}
fn vamaxq_f64(a: f64, b: f64) -> f64 {
    if (a > b) {
        return a;
    }
    return b;
}

fn run_checks() -> void {
    var a16x4: f32 = 1.0;
    var b16x4: f32 = 2.0;
    var a32x2: f32 = 1.0;
    var b32x2: f32 = 2.0;
    var a64x2: f64 = 1.0;
    var b64x2: f64 = 2.0;
    var r: f32 = 0.0;
    r = vamin_f16(a16x4, b16x4);
    r = vaminq_f16(a16x4, b16x4);
    r = vamin_f32(a32x2, b32x2);
    r = vaminq_f32(a32x2, b32x2);
    var d: f64 = vaminq_f64(a64x2, b64x2);
    r = vamax_f16(a16x4, b16x4);
    r = vamaxq_f16(a16x4, b16x4);
    r = vamax_f32(a32x2, b32x2);
    r = vamaxq_f32(a32x2, b32x2);
    d = vamaxq_f64(a64x2, b64x2);
}

fn main() -> i32 {
    run_checks();
    return 0;
}
