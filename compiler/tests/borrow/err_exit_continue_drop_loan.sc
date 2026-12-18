// q: Q41 Q81 Q82 Q124
// A `continue` leaves the block holding the owner `p`; the owner's drop runs
// on the exit edge while the shared loan stored in `r` is still live (used
// after the loop), which is E001 at the drop on the continue path.
// expect: E001 line 12 col 19
fn f(n: i32) -> i32 {
    var out: i32 = 0;
    var r: ref(i32) = &out;
    var i: i32 = 0;
    while i < n {
        if i == 1 {
            const p: own(i32) = box(i);
            r = &p;
            i += 1;
            continue;
        }
        i += 1;
    }
    return *r;
}

fn main() -> i32 {
    return f(2);
}
