// expect: E325 line 2
pub fn g(a: lifetime)(x: ref(a, i32)) -> typeof(x) { return x; }
