// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-abs-invalid.c
// tags: sema
// review: fixed main added so the file builds and runs
// c-note: expected-no-diagnostics upstream. The C test declares the vector
// type int1 (int __attribute__((__vector_size__(4)))) and calls abs on a value
// of it, checking that the builtin abs does not accept vectors. SafeC has no
// vector types, so int1 is the equivalent i32 and the call is the ordinary
// scalar abs; the no-diagnostics property is kept. main added (C has none).
fn abs(x: i32) -> i32 {
    return x;
}

type int1 = i32;

fn test_vector_abs(x: int1) -> void {
    var r: i32 = abs(x);
}

fn main() -> i32 {
    test_vector_abs(0);
    return 0;
}
