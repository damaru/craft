// dump: sir
// q: Q79
// Defers run in reverse registration order on return and fall-through, with
// the scope's owner drops after them.
fn lifo(n: i32) -> i32 {
    const a: own(i32) = box(n);
    defer {
        const d1: own(i32) = box(1);
    }
    const b: own(i32) = box(n + 1);
    defer {
        const d2: own(i32) = box(2);
    }
    if n > 0 {
        return *a + *b;
    }
    return *b;
}
