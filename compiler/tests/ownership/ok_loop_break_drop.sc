// dump: drops
// q: Q82
// A move then break leaves the owner Freed on the break exit and Owned on
// the normal exit; the normal exit receives the inserted static drop.
fn f(n: i32) -> i32 {
    var p: own(i32) = box(1);
    var i: i32 = 0;
    while i < n {
        if i == 1 {
            free(p);
            break;
        }
        i += 1;
    }
    return i;
}

fn main() -> i32 {
    return f(3);
}
