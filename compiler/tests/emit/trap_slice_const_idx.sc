// mode: run
// trap: index
// q: Q27
// SIR constant-index bounds check on a dynamic-length slice.
fn main() -> i32 {
    var a: [3]i32 = [1, 2, 3];
    const s: []i32 = a[0..2];
    return s[3];
}
