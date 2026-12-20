// mode: run
// q: Q41 Q122 Q124
// Port of prototype matchb/ok_borrow_in_arm.sc: a borrow formed inside one
// arm is dead before the arm ends, so freeing the owner after the match is
// accepted (non-lexical liveness).
fn f(n: i32) -> i32 {
    const c: own(i32) = box(1);
    match n {
        1 => { const b: ref(i32) = &c; }
        default => { }
    }
    free(c);
    return 0;
}

fn main() -> i32 {
    return f(1);
}
