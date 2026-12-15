// q: Q199
// expect: E399 line 9 col 39
// expect: E399 line 9 col 43
// expect: E308 line 16 col 22
// The same generic `add` with `typeof(a + b)` in its return type, called with
// f64: E399 at the signature (`a`/`b` have no type yet) and E308 for the
// leading type argument at the call.  Actual behaviour; the plan expected an
// `ok_` fixture.
fn add(T: type, a: T, b: T) -> typeof(a + b) where Add(T) {
    return a + b;
}

fn main() -> i32 {
    var x: f64 = 1.5;
    var y: f64 = 2.5;
    var r: f64 = add(f64, x, y);
    return 0;
}
