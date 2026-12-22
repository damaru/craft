// q: Q82
// A move/free on a loop-body path reaches the loop header through the
// back-edge; the next iteration's use is E002 naming the back-edge.
// expect: E002 line 10
fn f(n: i32) -> i32 {
    var p: own(i32) = box(1);
    var i: i32 = 0;
    while i < n {
        if i == 1 {
            free(p);
        }
        i += 1;
    }
    return i;
}

fn main() -> i32 {
    return f(3);
}
