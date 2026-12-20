// mode: run
// q: Q149 Q133
// Q149: a diverges function with no return and an unreachable exit is well
// formed; trap, a diverging call and `while true` have no exit edge.
fn fatal() diverges {
    trap("fatal");
}

fn relay() diverges {
    fatal();
}

fn spin() diverges {
    while true {
    }
}

fn main() -> i32 {
    return 0;
}
