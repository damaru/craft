// q: Q82
// Q82: after a join that moved or freed an owner on one branch, the owner is
// Moved; a later use is E002 naming the inserted drop and suggesting Option.
// expect: E002 line 14
// note: E002 line 12
// note: E002 line 11
// note: E002 line 14
// note: lint:implicit_drop line 11
fn f(c: bool) -> i32 {
    var p: own(i32) = box(1);
    if c {
        free(p);
    }
    return *p;
}

fn main() -> i32 {
    return f(true) + f(false);
}
