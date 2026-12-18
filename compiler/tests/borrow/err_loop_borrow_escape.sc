// q: Q81 Q124
// A loan of the loop-body local `y` escapes into the outer borrow variable
// `r`, which is used after the loop: the source is dropped at the end of the
// iteration while the borrow is still live, which is E017.
// expect: E017 line 11 col 15
fn f(n: i32) -> i32 {
    var a: i32 = 0;
    var r: ref(i32) = &a;
    var i: i32 = 0;
    while i < n {
        const y: i32 = i;
        r = &y;
        i += 1;
    }
    return *r;
}

fn main() -> i32 {
    return f(2);
}
