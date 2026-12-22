// q: Q199
// typeof of a parameter whose declared type carries a lifetime now
// resolves in the signature instead of reporting E325.
fn g(a: lifetime)(x: ref(a, i32)) -> typeof(x) { return x; }
