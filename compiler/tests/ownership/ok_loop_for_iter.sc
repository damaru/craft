// mode: run
// exit: 6
// q: Q41
// A for iterator loop with a fresh owner per iteration: each iteration frees
// its own value, and the loop scope drops nothing after it.
fn f(n: i32) -> i32 {
    var total: i32 = 0;
    for i in 0..n {
        const p: own(i32) = box(i);
        total += *p;
        free(p);
    }
    return total;
}

fn main() -> i32 {
    return f(4);
}
