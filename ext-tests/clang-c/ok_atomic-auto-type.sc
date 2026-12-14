// source: refs/rust/src/llvm-project/clang/test/Sema/atomic-auto-type.c
// tags: sema
// review: ok
// c-note: expected-no-diagnostics upstream. The test checks that __auto_type
// works with _Atomic in either order: `__auto_type _Atomic xa = x` and
// `_Atomic __auto_type ax = x` both have type _Atomic double. SafeC has no
// _Atomic type, no __auto_type and no __builtin_types_compatible_p/__typeof__,
// so the two variables are declared with the deduced type f64 and the
// type-compatibility asserts are dropped.
fn main() -> i32 {
    var x: f64 = 37.0;
    var xa: f64 = x;
    var ax: f64 = x;
    return 0;
}
