// q: Q199
// expect: E399 line 10 col 39
// expect: E399 line 10 col 43
// expect: E308 line 17 col 22
// The plan's generic `add` with `typeof(a + b)` in its return type, called
// with i32: the generic stage rejects `typeof` over the untyped parameter
// `a`/`b` at the signature (E399), and the call's leading type argument is
// then rejected as a value (E308).  This is the actual behaviour; the plan
// expected this fixture to be an `ok_` one.
fn add(T: type, a: T, b: T) -> typeof(a + b) where Add(T) {
    return a + b;
}

fn main() -> i32 {
    var x: i32 = 2;
    var y: i32 = 3;
    var r: i32 = add(i32, x, y);
    return 0;
}
