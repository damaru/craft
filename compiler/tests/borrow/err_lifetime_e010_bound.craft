// q: Q76 Q9
// expect: E010 line 7
// §10.6: returning a value of `ref(b, T)` where the result is `ref(a, T)`
// needs the bound `b: a`; without it the body is E010 naming both lifetimes
// and suggesting the bound.
fn pick(a: lifetime, b: lifetime)(x: ref(a, i32), y: ref(b, i32)) -> ref(a, i32) {
    return y;
}
fn main() -> i32 { return 0; }
