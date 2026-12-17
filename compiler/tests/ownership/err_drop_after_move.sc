// q: Q41
// Moving an owner and then dropping the source is E002.
// expect: E002 line 7
fn f() -> void {
    var p: own(i32) = box(1);
    const q: own(i32) = p;
    drop(p);
    free(q);
}

fn main() -> i32 {
    f();
    return 0;
}
