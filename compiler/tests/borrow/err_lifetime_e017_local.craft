// q: Q76
// expect: E017 line 8
// §10.5: returning a borrow of a local variable is E017 (borrow outlives its
// source); annotating the result with the parameter lifetime `a` does not
// give the local the same lifetime.
fn leak(a: lifetime, x: ref(a, i32)) -> ref(a, i32) {
    var z: i32 = 1;
    const r: ref(i32) = &z;
    return r;
}
fn main() -> i32 { return 0; }
