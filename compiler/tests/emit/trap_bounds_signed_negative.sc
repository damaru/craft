// q: Q160
// A signed index expression in a signed induction loop still rejects a
// negative index even though its stored bit pattern is large.
// trap: index -1 out of range for length 3
fn main() -> i32 {
    var a: [3]i32 = [1, 2, 3];
    const s: []i32 = a[..];
    var acc: i32 = 0;
    for i in 0..3 {
        acc = acc + s[i - 1];
    }
    return acc;
}
