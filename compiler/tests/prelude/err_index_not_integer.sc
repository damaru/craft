// expect: E505 line 11
// q: Q106
// A key of an array must be an integer type: Integer(K) fails for f64, so
// the generic call's `where Integer(K)` is E505 (language §4.3).
fn at(T: type, K: type, a: ref([3]T), k: K) -> T where Integer(K), Copy(T) {
    return a[k];
}

fn main() -> i32 {
    const a: [3]i32 = [1, 2, 3];
    return at(i32, f64, &a, 1.0);
}
