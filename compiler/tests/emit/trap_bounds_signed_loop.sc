// q: Q160
// A signed induction loop keeps its per-access signed bounds check.
// trap: index 3 out of range for length 3
fn main() -> i32 {
    var a: [3]i32 = [1, 2, 3];
    const s: []i32 = a[..];
    var acc: i32 = 0;
    var i: i32 = 0;
    while i < 5 {
        acc = acc + s[i];
        i = i + 1;
    }
    return acc;
}
