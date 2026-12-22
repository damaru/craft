// q: Q82
// A clean conditional drop (Q82): the owner stays Owned on one branch and is
// freed on the other, so a static drop is inserted on the Owned branch.  The
// inserted drop is reported as an `implicit_drop` lint note and the program
// is accepted.
// note: lint:implicit_drop line 14 col 9
fn f(c: bool) -> i32 {
    var p: own(i32) = box(1);
    var r: i32 = 0;
    if c {
        free(p);
        r = 1;
    } else {
        r = *p;
    }
    return r;
}

fn main() -> i32 {
    return f(true);
}
