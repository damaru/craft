// q: Q81 Q82 Q122 Q124
// A shared loan of `a` created before a loop is live across the back-edge
// (it is used after the loop), so writing `a` in the body is E001.
// expect: E001 line 10 col 9
fn f(n: i32) -> i32 {
    var a: i32 = 0;
    const r: ref(i32) = &a;
    var i: i32 = 0;
    while i < n {
        a = 1;
        i += 1;
    }
    return *r;
}

fn main() -> i32 {
    return f(2);
}
