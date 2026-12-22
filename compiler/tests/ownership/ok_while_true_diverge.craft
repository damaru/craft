// mode: run
// q: Q149 Q133
// Q149: `while true` with no targeting break has no exit edge; a function
// whose only path returns from inside the loop has no reachable fall-through.
fn spin() diverges {
    while true {
    }
}

fn tail() -> i32 {
    while true {
        return 7;
    }
}

fn main() -> i32 {
    return 0;
}
