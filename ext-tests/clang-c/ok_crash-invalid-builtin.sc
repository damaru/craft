// source: refs/rust/src/llvm-project/clang/test/Sema/crash-invalid-builtin.c
// tags: sema
// review: ok
// c-note: upstream (PR23086) is a single malformed declaration
// `__builtin_isinf(...);` with three expected errors (missing type
// specifier defaults to int, ISO C requires a named parameter before
// '...', cannot redeclare builtin '__builtin_isinf'). An ok_ file must be
// well formed while keeping the shape, so the implicit-int variadic
// redeclaration becomes a well-formed stub fn __builtin_isinf(x: f64)
// -> i32 returning 1 for magnitudes above 1e308 and 0 otherwise, and the
// bare '...' parameter list is dropped. main is added (C test has none)
// and checks a finite argument returns 0.
fn __builtin_isinf(x: f64) -> i32 {
    if (x > 1.0e308) { return 1; }
    if (x < -1.0e308) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (__builtin_isinf(1.0) != 0) { bad += 1; }
    if (__builtin_isinf(0.0) != 0) { bad += 1; }
    return bad;
}
