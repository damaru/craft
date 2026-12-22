// mode: run
// q: Q81 Q82 Q122 Q124
// Labelled `break` and `continue` with a shared loan of an outer local that
// is used after the labelled loop: the loan is dead on the exit edge and no
// conflicting access exists, so the loop is accepted.
fn f(n: i32) -> i32 {
    var a: i32 = 0;
    const r: ref(i32) = &a;
    var i: i32 = 0;
    outer: while i < n {
        var j: i32 = 0;
        while j < n {
            if j == 1 {
                break outer;
            }
            if j == 2 {
                j += 1;
                continue;
            }
            j += 1;
        }
        i += 1;
        if *r > 1 {
            continue outer;
        }
    }
    return *r + a;
}

fn main() -> i32 {
    return f(2);
}
