// expect: E505 line 12
// q: Q94
// f64 satisfies PartialOrd but never Ord (generics.md §4, Q94): a call with
// `where Ord(T)` is E505.
fn max2(T: type, a: T, b: T) -> T where Ord(T) {
    return a;
}

fn main() -> i32 {
    var a: f64 = 1.0;
    var b: f64 = 2.0;
    var m: f64 = max2(f64, a, b);
    return 0;
}
