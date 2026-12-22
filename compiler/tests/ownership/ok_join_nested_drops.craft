// dump: drops
// q: Q82 Q41
// Nested joins: the inner if inserts a drop on each branch that keeps its
// owner, and the outer join inserts drops for both owners on the else edge.
fn h(a: bool, b: bool) -> i32 {
    var p: own(i32) = box(1);
    var q: own(i32) = box(2);
    var r: i32 = 0;
    if a {
        if b {
            r = *p;
            free(p);
        } else {
            r = *q;
            free(q);
        }
    } else {
        r = 3;
    }
    return r;
}

fn main() -> i32 {
    return h(true, true) + h(true, false) + h(false, false);
}
