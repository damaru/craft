// mode: run
// q: Q156
// A local requirement stands in for std/hash's Hash, which Q156 places in
// std/hash rather than the prelude.
requirement Hash(T: type) { }
// ISS-683: a constrained type's `where` bounds are implied in any function
// whose parameter or return types mention it, recursively through type
// arguments and the constructors that wrap them.  `&Map(K, i32)` in the
// signature puts `Hash(K)` and `Eq(K)` in scope, so `lookup_or_zero` needs no
// restated `where`.
struct Map(K: type, V: type) where Hash(K), Eq(K) {
    key: K,
    value: V,
}

fn Map(K: type, V: type).get(self: ref(Map(K, V)), k: ref(K)) -> Option(V) {
    return Option.None;
}

fn lookup_or_zero(K: type, m: ref(Map(K, i32)), k: ref(K)) -> i32 {
    return m.get(k) or 0;
}

// Nested: the Map(K, i32) inside Option(...) implies the bounds as well.
fn nested(K: type, p: ref(Option(Map(K, i32)))) -> i32 {
    return 0;
}

fn main() -> i32 {
    return 0;
}
