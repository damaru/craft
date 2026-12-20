// mode: run
// exit: 2
// q: Q106
// A generic function indexes a generic array with an `Integer(K)` key: the
// index requirement is the constraint (language §7.1, §4.3).
fn at(T: type, K: type, a: ref([3]T), k: K) -> T where Integer(K), Copy(T) {
    return a[k];
}

fn main() -> i32 {
    const a: [3]i32 = [1, 2, 3];
    return at(i32, usize, &a, 1);
}
