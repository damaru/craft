// q: Q204
// Q204 §4.2: the caller itself declares a superset of the callee's features,
// so the call is safe without `unsafe`.
pragma(target_features("avx2", "fma"))
fn fast(x: i32) -> i32 {
    return x + 1;
}

pragma(target_features("avx2", "fma", "avx512f"))
fn caller(x: i32) -> i32 {
    return fast(x);
}
