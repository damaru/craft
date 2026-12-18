// q: Q82 Q122 Q124
// Conditional drop with a live loan (Q82): `p` is freed on the `if` branch
// and stays Owned on the `else` branch, so the join inserts a static drop of
// `p` on the else edge.  `r` holds a loan of `p` that is used after the join,
// so that inserted drop is E001, and the inserted drop also names the
// implicit_drop lint note.
// expect: E001 line 15 col 13
fn f(c: bool) -> i32 {
    var p: own(i32) = box(1);
    var other: i32 = 0;
    var r: ref(i32) = &other;
    if c {
        free(p);
    } else {
        r = &p;
    }
    return *r;
}

fn main() -> i32 {
    return f(true);
}
