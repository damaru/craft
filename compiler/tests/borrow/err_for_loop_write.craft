// q: Q85 Q122
// A `for x in &a` over an array holds a shared borrow of `a` for the whole
// loop, so writing `a[0]` in the body is E001 (Q85 built-in for form).
// expect: E001 line 8 col 10
fn f(var a: [3]i32) -> i32 {
    var total: i32 = 0;
    for x in &a {
        a[0] = x;
        total += x;
    }
    return total;
}

fn main() -> i32 {
    return f([1, 2, 3]);
}
