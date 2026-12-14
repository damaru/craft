// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-fp16-target.c
// tags: sema aarch64
// review: fixed corrected the c-note: vabdh_f16 is the scalar half FABD |a-b|, not a vector pairwise op
// c-note: upstream checks that the FP16 neon intrinsic vabdh_f16 is usable when
// the function has the fullfp16 target feature and errors otherwise.
// float16_t is __fp16, which SafeC does not have; f32 is the nearest float
// type, and vabdh_f16 (scalar half-precision absolute difference, FABD) is
// written as the scalar absolute difference |a - b| of the two f32 values. The
// target attributes are dropped; the `undefined` function keeps the failing
// case as a plain call. main is added for the run-mode area.
fn vabdh_f16(a: f32, b: f32) -> f32 {
    if (a > b) {
        return a - b;
    }
    return b - a;
}

fn test_fullfp16(f16: f32) -> f32 {
    return vabdh_f16(f16, f16);
}

fn fp16(f16: f32) -> f32 {
    return vabdh_f16(f16, f16);
}

fn test_fp16_arch(f16: f32) -> f32 {
    return vabdh_f16(f16, f16);
}

fn test_plusfp16(f16: f32) -> f32 {
    return vabdh_f16(f16, f16);
}

fn undefined(f16: f32) -> f32 {
    // needs target feature fullfp16
    return vabdh_f16(f16, f16);
}

fn main() -> i32 {
    var x: f32 = 1.0;
    return (test_fullfp16(x) + fp16(x) + test_fp16_arch(x) + test_plusfp16(x)
        + undefined(x)) as i32;
}
