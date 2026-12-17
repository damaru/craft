// expect: E505 line 14
// q: Q156
// Widening implied bounds does not bypass the type's `where` clause: the
// `Hash(K)` of `Box` implied by the signature still rejects a concrete key
// that satisfies no `Hash` satisfaction, at the type expression.
requirement Hash(T: type) { }

struct Box(K: type) where Hash(K) {
    key: K,
}

struct NoHash { v: mut(i32) }

fn bad(m: ref(Box(NoHash))) -> i32 {
    return 0;
}

fn main() -> i32 {
    return 0;
}
