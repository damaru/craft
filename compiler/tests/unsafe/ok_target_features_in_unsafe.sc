// q: Q204
// Q204 §4.2: a `target_features` call is accepted inside `unsafe`.
pragma(target_features("avx2", "fma"))
fn fast(x: i32) -> i32 {
    return x + 1;
}

fn caller(x: i32) -> i32 {
    return unsafe { fast(x) };
}
