// source: refs/rust/src/llvm-project/clang/test/Parser/altivec-non-type-vector.c
// tags: parser altivec
// review: ok
// c-note: upstream checks that a function named `vector` does not turn `vector`
// into a type keyword, so `vector unsigned int v = {0};` still parses as a
// declaration using the Altivec vector type. SafeC has no Altivec vector types,
// so `vector unsigned int` becomes a [4]c_uint array and `vector` is kept as the
// function name. The empty parameter list of `int vector(void)` is kept as an
// explicit `()`. main is added for run mode.
fn vector() -> i32 {
    return 0;
}

fn test_vector() -> void {
    var v: [4]c_uint = [0, ..];
    var first: c_uint = v[0];
}
fn main() -> i32 {
    test_vector();
    return vector();
}
