// dump: sir
// q: Q79
// Defers in nested scopes, across loop iterations and on return, continue and
// break exits (each exit edge lowers its own copy).
fn nested(n: i32) -> i32 {
    defer {
        const outer: own(i32) = box(1);
    }
    var i: i32 = 0;
    while i < n {
        defer {
            const step: own(i32) = box(2);
        }
        if i == 1 {
            return i;
        }
        i += 1;
    }
    return i;
}

fn loop_defers(n: i32) -> i32 {
    var s: i32 = 0;
    for i in 0..n {
        defer {
            const t: own(i32) = box(3);
        }
        if i == 1 { continue; }
        if i == 3 { break; }
        s += i;
    }
    return s;
}
