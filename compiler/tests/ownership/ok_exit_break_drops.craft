// dump: drops
// q: Q41
// break out of a loop with live owners in two scopes: the inner owner drops
// before the outer owner on the break edge.
fn f(n: i32) -> i32 {
    var total: i32 = 0;
    var i: i32 = 0;
    while i < n {
        const outer: own(i32) = box(i);
        {
            const inner: own(i32) = box(i + 1);
            if i == 2 {
                break;
            }
        }
        i += 1;
    }
    return total;
}

fn main() -> i32 {
    return f(4);
}
