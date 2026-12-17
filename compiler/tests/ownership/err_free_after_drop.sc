// q: Q41
// drop consumes an owner (Owned -> Freed); a later free is E002.
// expect: E002 line 7
fn f() -> void {
    var p: own(i32) = box(1);
    drop(p);
    free(p);
}

fn main() -> i32 {
    f();
    return 0;
}
