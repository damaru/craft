// mode: run
// exit: 2
// q: Q82 Q43
// Reassigning the owner on every path back keeps the loop header Owned.
fn f(n: i32) -> i32 {
    var p: own(i32) = box(1);
    var i: i32 = 0;
    while i < n {
        free(p);
        p = box(i);
        i += 1;
    }
    return *p;
}

fn main() -> i32 {
    return f(3);
}
