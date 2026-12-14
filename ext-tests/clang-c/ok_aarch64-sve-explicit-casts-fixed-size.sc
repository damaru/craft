// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-sve-explicit-casts-fixed-size.c
// tags: sema aarch64
// review: ok
// c-note: expected-no-diagnostics upstream. Each CAST macro defines a function
// that casts a vector of one SVE type to another and stores it in the target
// parameter B. SafeC has no SVE vector types, so each lane type maps to a
// scalar (svfloat32_t/fixed_float32_t -> f32, the 64-bit forms -> f64,
// svint32_t/fixed_int32_t -> i32, the 64-bit forms -> i64), and the cast is
// written as the explicit `as` conversion the C cast performs. Assigning to a
// parameter is E003, so each function returns the converted value instead of
// writing it to B; the signature keeps the source argument and the target type
// as the return type, and the `_to_` names of the macro expansion are kept.
// main is added for the run-mode area.
fn fixed_float32_t_to_svfloat32_t(a: f32) -> f32 { return a as f32; }
fn svfloat32_t_to_fixed_float32_t(a: f32) -> f32 { return a as f32; }
fn fixed_float32_t_to_svfloat64_t(a: f32) -> f64 { return a as f64; }
fn svfloat64_t_to_fixed_float32_t(a: f64) -> f32 { return a as f32; }
fn fixed_float32_t_to_svint32_t(a: f32) -> i32 { return a as i32; }
fn svint32_t_to_fixed_float32_t(a: i32) -> f32 { return a as f32; }
fn fixed_float32_t_to_svint64_t(a: f32) -> i64 { return a as i64; }
fn svint64_t_to_fixed_float32_t(a: i64) -> f32 { return a as f32; }

fn fixed_float64_t_to_svfloat32_t(a: f64) -> f32 { return a as f32; }
fn svfloat32_t_to_fixed_float64_t(a: f32) -> f64 { return a as f64; }
fn fixed_float64_t_to_svfloat64_t(a: f64) -> f64 { return a as f64; }
fn svfloat64_t_to_fixed_float64_t(a: f64) -> f64 { return a as f64; }
fn fixed_float64_t_to_svint32_t(a: f64) -> i32 { return a as i32; }
fn svint32_t_to_fixed_float64_t(a: i32) -> f64 { return a as f64; }
fn fixed_float64_t_to_svint64_t(a: f64) -> i64 { return a as i64; }
fn svint64_t_to_fixed_float64_t(a: i64) -> f64 { return a as f64; }

fn fixed_int32_t_to_svfloat32_t(a: i32) -> f32 { return a as f32; }
fn svfloat32_t_to_fixed_int32_t(a: f32) -> i32 { return a as i32; }
fn fixed_int32_t_to_svfloat64_t(a: i32) -> f64 { return a as f64; }
fn svfloat64_t_to_fixed_int32_t(a: f64) -> i32 { return a as i32; }
fn fixed_int32_t_to_svint32_t(a: i32) -> i32 { return a as i32; }
fn svint32_t_to_fixed_int32_t(a: i32) -> i32 { return a as i32; }
fn fixed_int32_t_to_svint64_t(a: i32) -> i64 { return a as i64; }
fn svint64_t_to_fixed_int32_t(a: i64) -> i32 { return a as i32; }

fn fixed_int64_t_to_svfloat32_t(a: i64) -> f32 { return a as f32; }
fn svfloat32_t_to_fixed_int64_t(a: f32) -> i64 { return a as i64; }
fn fixed_int64_t_to_svfloat64_t(a: i64) -> f64 { return a as f64; }
fn svfloat64_t_to_fixed_int64_t(a: f64) -> i64 { return a as i64; }
fn fixed_int64_t_to_svint32_t(a: i64) -> i32 { return a as i32; }
fn svint32_t_to_fixed_int64_t(a: i32) -> i64 { return a as i64; }
fn fixed_int64_t_to_svint64_t(a: i64) -> i64 { return a as i64; }
fn svint64_t_to_fixed_int64_t(a: i64) -> i64 { return a as i64; }

fn main() -> i32 {
    var fi: i32 = 3;
    var fl: i64 = 4;
    var ff: f32 = 1.0;
    var fd: f64 = 2.0;
    var r: i32 = fixed_int32_t_to_svfloat32_t(fi) as i32;
    r = r + fixed_int64_t_to_svint32_t(fl);
    r = r + fixed_float32_t_to_svint32_t(ff);
    r = r + fixed_float64_t_to_svint64_t(fd) as i32;
    return r - 10;
}
