// flags: --target-key=features=avx2,fma
// q: Q204
// Q204 §4.2: the selected target guarantees `avx2` and `fma`, so the call is
// safe without `unsafe`.
pragma(target_features("avx2", "fma"))
fn fast(x: i32) -> i32 {
    return x + 1;
}

fn caller(x: i32) -> i32 {
    return fast(x);
}
