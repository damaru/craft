// dump: drops
// q: Q41
// continue leaves the inner block and the loop body scope with live owners;
// the drops run innermost first before the back-edge.
fn f(n: i32) -> i32 {
    var sum: i32 = 0;
    var i: i32 = 0;
    while i < n {
        const a: own(i32) = box(i);
        {
            const b: own(i32) = box(i + 1);
            i += 1;
            if i == 2 {
                continue;
            }
        }
        sum += *a;
    }
    return sum;
}

fn main() -> i32 {
    return f(4);
}
