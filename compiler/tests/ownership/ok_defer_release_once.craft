// dump: drops
// q: Q79 Q41
// An owner released in a defer is not dropped again by scope exit; the
// other owner is still dropped normally.
fn f() -> i32 {
    var p: own(i32) = box(1);
    var q: own(i32) = box(2);
    defer {
        drop(p);
    }
    return *q;
}

fn main() -> i32 {
    return f();
}
