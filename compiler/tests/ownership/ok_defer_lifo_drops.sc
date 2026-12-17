// dump: drops
// q: Q79 Q41
// Defer bodies run in reverse registration order, interleaved LIFO with the
// scope's owner drops on return and fall-through exits.
fn f(n: i32) -> i32 {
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

fn main() -> i32 {
    return f(1) + f(0);
}
