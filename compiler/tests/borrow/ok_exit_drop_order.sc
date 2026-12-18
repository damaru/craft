// dump: drops
// q: Q41 Q82 Q124
// Drop order on break, continue and return with live owners: the inner block
// drops before the loop-body owner on `continue` and `break`, and the
// return edge drops the inner owners before the outer one.
fn f(n: i32) -> i32 {
    var sum: i32 = 0;
    var i: i32 = 0;
    while i < n {
        const outer: own(i32) = box(i);
        {
            const inner: own(i32) = box(i + 1);
            if i == 0 {
                i += 1;
                continue;
            }
            if i == 1 {
                break;
            }
        }
        sum += *outer;
        i += 1;
    }
    {
        const a: own(i32) = box(1);
        const b: own(i32) = box(2);
        return sum + *a + *b;
    }
}

fn main() -> i32 {
    return f(3);
}
