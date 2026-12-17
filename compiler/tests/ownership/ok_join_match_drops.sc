// dump: drops
// q: Q82 Q124
// Q82: a match arm that frees an owner makes the join Moved; the arm that
// leaves it owned gets the inserted drop.
fn g(n: i32) -> i32 {
    var p: own(i32) = box(1);
    var r: i32 = 0;
    match n {
        0 => { r = *p; free(p); }
        default => { r = 1; }
    }
    return r;
}

fn main() -> i32 {
    return g(0) + g(1);
}
