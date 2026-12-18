// expect: E400 line 11 col 16
// q: Q204
// Q204 §4.2: calling a `target_features` function is unsafe unless the build
// target or the caller guarantees every named feature.
pragma(target_features("avx2", "fma"))
fn fast(x: i32) -> i32 {
    return x + 1;
}

fn caller(x: i32) -> i32 {
    return fast(x);
}
