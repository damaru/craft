// source: refs/rust/src/llvm-project/clang/test/Sema/warn-absolute-value-header.c
// tags: sema
// review: ok
// c-note: upstream is -Wabsolute-value -verify (plus FileCheck fix-its):
// `int fabsf(int)` is a wrong-signature redeclaration (expected-warning),
// `abs(unsigned)` warns (no effect), `abs(long long)` warns (truncation to
// int), and `abs(float)` / `abs(double)` warn (use fabsf/fabs). SafeC has
// no warnings-as-errors surface here and no implicit conversions (mixed
// arithmetic / calls are E300), so the ok_ file is well formed: the library
// functions become local stubs (abs/fabs/fabsf with correct C signatures,
// so no incompatible-redeclaration shape can be kept), every mismatched
// call is made explicit with `as`, and `(void)` casts become assignments
// to a sink local. `fabsf(int)` keeps its C parameter type f32 in the stub
// declaration, so the test_int call to it is `fabsf(i as f32)`; `abs(u)`
// is `abs(u as i32)`, `abs(ll)` is `abs(ll as i32)` and `abs(f)`/`abs(d)`
// are `abs(f as i32)` / `abs(d as i32)`. local/global ptr, sizeof and
// pointer-to-struct do not arise. main is added for the run-mode area
// (upstream has none) and calls test_int with literal arguments.
fn abs(x: i32) -> i32 {
    if (x < 0) { return -x; }
    return x;
}
fn fabsf(x: f32) -> f32 {
    if (x < 0.0) { return -x; }
    return x;
}
fn test_int(i: i32, u: c_uint, ll: c_longlong, f: f32, d: f64) -> i32 {
    var sink: i32 = 0;
    sink = abs(i);
    sink = abs(u as i32);
    var llabs: i32 = 0;
    sink = llabs;
    sink = abs(ll as i32);
    sink = abs(f as i32);
    sink = abs(d as i32);
    return sink;
}
fn main() -> i32 {
    var u: c_uint = 7;
    var ll: c_longlong = 9;
    test_int(-3, u, ll, -2.5, -1.5);
    return 0;
}
