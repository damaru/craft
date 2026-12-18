// q: Q41 Q82 Q122 Q124
// Port of prototype matchb/err_conflict_in_arm.sc: a shared loan of an owner
// is live through a match; freeing the owner in one arm conflicts with it
// (E001), and the branch where the owner stays Owned receives a static
// inserted drop at the join while the same loan is live (E001).
// expect: E001 line 12 col 20
// expect: E001 line 15 col 12
fn f(n: i32) -> i32 {
    const c: own(i32) = box(1);
    const b: ref(i32) = &c;
    match n {
        1 => { free(c); }
        default => { }
    }
    return *b;
}

fn main() -> i32 {
    return f(1);
}
