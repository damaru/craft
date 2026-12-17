// dump: drops
// q: Q124 Q36
// SI-066: a whole-struct by-value destructure moves each field into a fresh
// binding; the source is consumed and not dropped again.
pragma(no_copy)
struct Inner {
    x: i32,
    p: own(i32),
}

struct Pair {
    a: Inner,
    b: Inner,
}

fn f(p: Pair) -> i32 {
    const Pair { a, b } = p;
    return a.x + b.x + *a.p + *b.p;
}

fn main() -> i32 {
    return f(Pair {
        a: Inner { x: 1, p: box(10) },
        b: Inner { x: 2, p: box(20) },
    });
}
