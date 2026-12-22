// mode: run
// q: Q94
// A constraint that implies a prerequisite needs no repetition: `Ord(K)`
// implies `Eq(K)` implies `PartialEq(K)`, so `==` on an abstract `K`
// constrained only by `Ord(K)` is allowed.
fn same(K: type, a: K, b: K) -> bool where Ord(K) {
    return a == b;
}

fn main() -> i32 {
    return 0;
}
