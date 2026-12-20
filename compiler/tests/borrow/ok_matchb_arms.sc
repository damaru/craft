// mode: run
// exit: 1
// q: Q41 Q82 Q124
// Port of prototype matchb/ok_arms.sc: every arm branches from the state
// before the match, so assigning a local in each arm and freeing the owner
// after the match is accepted.
fn f(n: i32) -> i32 {
    const c: own(i32) = box(1);
    var r: i32 = 0;
    match n {
        1 => { r = 1; }
        2 => { r = 2; }
        default => { r = 3; }
    }
    free(c);
    return r;
}

fn main() -> i32 {
    return f(1);
}
