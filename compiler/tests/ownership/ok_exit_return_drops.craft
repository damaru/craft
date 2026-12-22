// dump: drops
// q: Q41
// return from two nested scopes with live owners: inner drops before outer
// on the return edge, and the fall-through scope exit does the same.
fn f(n: i32) -> i32 {
    const outer: own(i32) = box(n);
    {
        const inner: own(i32) = box(n + 1);
        if n > 0 {
            return *outer + *inner;
        }
    }
    return *outer;
}

fn main() -> i32 {
    return f(1) + f(0);
}
