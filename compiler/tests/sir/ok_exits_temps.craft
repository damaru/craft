// dump: sir
// q: Q140
// Temporary scopes: a temporary owner in an if condition is dropped before
// the branch; one in a match scrutinee lives to the end of the statement; one
// in a let initialiser is dropped at the end of that statement.
fn cond(n: i32) -> i32 {
    if *box(n) > 0 {
        return 1;
    }
    return 0;
}

fn scrut(n: i32) -> i32 {
    const r: i32 = match *box(n) {
        0 => 10,
        default => 20,
    };
    return r;
}

fn stmt(n: i32) -> i32 {
    const x: i32 = *box(n);
    return x;
}
