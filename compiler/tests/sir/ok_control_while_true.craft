// dump: sir
// q: Q24
// A literal `while true` without a targeting break has no exit edge; with
// one it exits to the break target.
fn spin(begin: i32) -> i32 {
    var n: i32 = begin;
    while true {
        while true {
            if n > 0 { return n; }
            n += 1;
        }
    }
}

fn once(begin: i32) -> i32 {
    var n: i32 = begin;
    while true {
        n += 1;
        if n > 3 { break; }
    }
    return n;
}
