// dump: sir
// q: Q41
// Scope drops: nested blocks with owned locals leave inner-first LIFO drops
// on every exit, including early returns.
fn drop_order(n: i32) -> i32 {
    const first: own(i32) = box(n);
    {
        const second: own(i32) = box(n + 1);
        if n > 0 {
            return *second + *first;
        }
        const third: own(i32) = box(n + 2);
        if n < 0 {
            return *third + *second;
        }
    }
    return *first;
}
