// q: Q79
// Q79: a defer body is checked on each exit edge; freeing the owner on the
// return edge before the defer copy makes the defer's free E002, naming the
// return exit edge.
// expect: E002 line 9
fn f(n: i32) -> i32 {
    var p: own(i32) = box(n);
    defer {
        free(p);
    }
    if n > 0 {
        free(p);
        return 1;
    }
    return 0;
}

fn main() -> i32 {
    return f(1) + f(0);
}
