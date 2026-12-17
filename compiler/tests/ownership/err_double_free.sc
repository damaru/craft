// q: Q41
// A second free of an owner is E002.
// expect: E002 line 7
fn f() -> void {
    var p: own(i32) = box(1);
    free(p);
    free(p);
}

fn main() -> i32 {
    f();
    return 0;
}
