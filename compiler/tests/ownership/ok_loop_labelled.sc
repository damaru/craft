// mode: run
// q: Q82
// Labelled break and continue with an owner: the exit joins Freed and Owned
// and inserts a drop on the Owned exit edge.
fn f(n: i32) -> i32 {
    var p: own(i32) = box(1);
    var i: i32 = 0;
    outer: while i < n {
        var j: i32 = 0;
        inner: while j < n {
            if j == 1 {
                free(p);
                break outer;
            }
            if j == 2 {
                continue outer;
            }
            j += 1;
        }
        i += 1;
    }
    return i;
}

fn main() -> i32 {
    return f(3);
}
