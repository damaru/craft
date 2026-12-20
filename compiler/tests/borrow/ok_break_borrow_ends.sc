// mode: run
// exit: 5
// q: Q81 Q122 Q124 Q6
// A borrow created in a loop body ends at its last use before the `break`;
// after the loop the outer local can be written again without conflict.
fn f(n: i32) -> i32 {
    var a: i32 = 0;
    var i: i32 = 0;
    while i < n {
        const r: ref(i32) = &a;
        const y: i32 = *r;
        if i == 1 {
            break;
        }
        a = y + 1;
        i += 1;
    }
    a = 5;
    return a;
}

fn main() -> i32 {
    return f(2);
}
