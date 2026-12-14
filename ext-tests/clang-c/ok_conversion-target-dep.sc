// source: refs/rust/src/llvm-project/clang/test/Sema/conversion-target-dep.c
// tags: sema
// review: fixed the ld/d/f16f global accesses with statement-form `unsafe` blocks (ISS-173 E401)
// c-note: upstream is -verify=x86,arm -Wdouble-promotion
// -Wimplicit-float-conversion for x86_64 and armv7 targets: main assigns
// between long double ld, double d and _Float16 f16 (ld=d, d=ld, ld+=d,
// d+=ld, f16=ld, ld=f16, f16+=ld, ld+=f16) with x86-only, arm-only and
// both-target warnings. SafeC has no long double / _Float16 (`f16`
// reserved), no implicit float conversions and no target-dependent
// warnings, so: ld -> f64 global ld, d -> f64 global d, and _Float16 f16
// is represented as f32 global f16f (named f16f because `f16` is reserved),
// with every cross-precision assignment written explicitly as
// `x = (y as f64)` / `(y as f32)` casts (mixed float arithmetic E300 needs
// the operands cast to the destination type first). The upstream
// warn/no-warn matrix (2 targets x 8 assignments = 16 cells) folds to all
// 8 assignments kept in main with explicit casts, values tracked
// (d=2.0, ld=4.0, f16f=0.5), asserted at the end. main exists upstream
// (void main -> i32 main returning 0 on success).
var ld: f64 = 4.0;

var d: f64 = 2.0;

var f16f: f32 = 0.5;

fn main() -> i32 {
    // the three globals are read and written, so `const` is not an option and
    // every access goes through a statement-form `unsafe` block (ISS-173).
    unsafe {
        ld = d as f64;
        d = ld as f64;
        ld = (ld + d) as f64;
        d = (d + ld) as f64;
        f16f = ld as f32;
        ld = f16f as f64;
        f16f = (f16f as f64 + ld) as f32;
        ld = (ld + f16f as f64) as f64;
    }
    var lv: f64 = 0.0;
    var dv: f64 = 0.0;
    var fv: f32 = 0.0;
    unsafe {
        lv = ld;
        dv = d;
        fv = f16f;
    }
    if (lv != 12.0) { return 1; }
    if (dv != 6.0) { return 1; }
    if (fv != 8.0) { return 1; }
    return 0;
}
