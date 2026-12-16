// expect: E505 line 9
// q: Q109
// M4b B31 CB-3 / ISS-678: `%` is integer-only (language §7.1), so f64
// satisfies no Rem; the prelude satisfactions are the only answer.
fn rem_of(T: type, a: T, b: T) -> T where Rem(T) { return a % b; }
fn main() -> i32 {
    var a: f64 = 1.5;
    var b: f64 = 2.0;
    const r: f64 = rem_of(f64, a, b);
    return 0;
}
