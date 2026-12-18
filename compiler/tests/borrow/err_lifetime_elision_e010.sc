// q: Q76
// expect: E010 line 7
// expect: E010 line 10
// §10.6: a result borrow whose lifetime cannot be inferred is E010. Two
// borrow parameters with no `self` receiver make the elided result ambiguous;
// a result borrow with no borrow parameter at all has no source lifetime.
fn amb(a: lifetime, b: lifetime, x: ref(a, i32), y: ref(b, i32)) -> ref(i32) {
    return x;
}
fn none() -> ref(i32) {
    return unreachable();
}
fn main() -> i32 { return 0; }
