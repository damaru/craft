// expect: E505 line 12
// q: Q94
// f64 compares with `<` (PartialOrd) but never satisfies Ord, so a call with
// `where Ord(T)` is E505 (generics.md §4, Q94).
fn max2(T: type, a: T, b: T) -> T where Ord(T) {
    return a;
}

fn main() -> i32 {
    const a: f64 = 1.0;
    const b: f64 = 2.0;
    const m: f64 = max2(f64, a, b);
    return 0;
}
