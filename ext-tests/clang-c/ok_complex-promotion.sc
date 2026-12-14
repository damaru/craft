// source: refs/rust/src/llvm-project/clang/test/Sema/complex-promotion.c
// tags: sema
// review: fixed the f64 d global read with a statement-form `unsafe` block (float const is E603, ISS-173 E401)
// c-note: expected-no-diagnostics upstream. The C test checks the type of
// `float + _Imaginary 1i` with __builtin_classify_type and __typeof__, and
// sizeof of the complex result. SafeC has no _Complex/_Imaginary types, no
// __builtin_classify_type and no __typeof__, so the objects are declared with
// their real translations (f32 a, f64 d, i32 g), the complex value is modelled
// as a two-element [2]f64 (real, imaginary), and the classification checks are
// dropped.
var a: f32 = 0.0;
var d: f64 = 0.0;
var g: i32 = 0;

fn main() -> i32 {
    // a float global cannot be `const` (E603), so read d in an `unsafe` block
    var dv: f64 = 0.0;
    unsafe {
        dv = d;
    }
    // __typeof__(d + 1i) e; is _Complex double: 2 doubles.
    var e: [2]f64 = [dv, 1.0];
    if (sizeof([2]f64) != 2 * sizeof(f64)) { return 1; }
    return 0;
}
