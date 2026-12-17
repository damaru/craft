// dump: drops
// q: Q124
// Q124: a by-value destructure consumes its source and drops unbound owner
// parts at the destructuring statement in reverse field order.
struct Triple {
    a: own(i32),
    b: i32,
    c: own(i32),
}

fn f(t: Triple) -> i32 {
    const Triple { b, .. } = t;
    return b;
}

fn main() -> i32 {
    return f(Triple { a: box(1), b: 2, c: box(3) });
}
