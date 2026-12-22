// q: Q82 Q122 Q124
// Conditional drop at a match join with a live loan: arm 0 frees `p`, arm 1
// keeps it Owned while assigning `r = &p`; the join inserts a drop of `p` on
// arm 1's edge, where the loan of `p` is live (used after the match), so it
// is E001 (Q82, Q124).
// expect: E001 line 13 col 20
fn f(n: i32) -> i32 {
    var p: own(i32) = box(1);
    var other: i32 = 0;
    var r: ref(i32) = &other;
    match n {
        0 => { free(p); }
        1 => { r = &p; }
        default => { }
    }
    return *r;
}

fn main() -> i32 {
    return f(1);
}
