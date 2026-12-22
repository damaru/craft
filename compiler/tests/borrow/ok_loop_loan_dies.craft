// mode: run
// exit: 2
// q: Q81 Q122 Q124
// A loan created in a loop body whose last use precedes the write and the
// back-edge does not conflict (non-lexical liveness); the write is accepted.
fn f(n: i32) -> i32 {
    var a: i32 = 0;
    var i: i32 = 0;
    while i < n {
        const r: ref(i32) = &a;
        const y: i32 = *r;
        a = y + 1;
        i += 1;
    }
    return a;
}

fn main() -> i32 {
    return f(2);
}
