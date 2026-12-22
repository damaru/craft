// dump: drops
// q: Q82
// Q82: an owner moved/freed on one branch and still owned on the other gets
// a static drop inserted on the branch that kept it; no drop flag exists.
fn f(c: bool) -> i32 {
    var p: own(i32) = box(1);
    var r: i32 = 0;
    if c {
        r = *p;
        free(p);
    }
    return r;
}

fn main() -> i32 {
    return f(true) + f(false);
}
