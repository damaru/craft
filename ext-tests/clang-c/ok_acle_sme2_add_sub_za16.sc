// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sme2-intrinsics/acle_sme2_add_sub_za16.c
// tags: sema aarch64
// review: ok
// c-note: upstream is a -verify test: every call needs a target feature that is
// absent (sme,(sme-f16f16|sme-f8f16) for the f16 forms, sme,sme-b16b16 for the
// bf16 forms) and clang reports the missing-feature error. SafeC has no SVE
// types and no target features, so the vector arguments become scalar f32 and
// each add/sub into ZA becomes a scalar add/sub accumulation, keeping the eight
// operations and their order. The slice index is folded into the initial value.
fn test_features(slice: c_uint, zn2: f32, zn4: f32, bzn2: f32, bzn4: f32) -> f32 {
    var r: f32 = slice as f32;
    r = r + zn2;
    r = r + zn4;
    r = r - zn2;
    r = r - zn4;
    r = r + bzn2;
    r = r + bzn4;
    r = r - bzn2;
    r = r - bzn4;
    return r;
}

fn main() -> i32 {
    var z: c_uint = 0;
    var r: f32 = test_features(z, 0.0, 0.0, 0.0, 0.0);
    return r as i32;
}
