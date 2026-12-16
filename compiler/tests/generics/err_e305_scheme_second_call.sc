// expect: E305 line 10
// expect: E305 line 10
// q: Q100
// M4b B31 CB-2 / ISS-678: every call of a generalised private function
// checks the plain-value restriction, not only the call that generalised it.
fn d(x) { return x + x; }
fn main() -> i32 {
    const a: i32 = d(3);
    var v: i32 = 5;
    const r: ref(i32) = d(&v);
    return a;
}
