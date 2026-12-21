// q: Q160
// Hoisted base+extent guard: base past the end traps at the loop condition.
// trap: index 6 out of range for length 4
fn main() -> i32 {
    var a: [4]u32 = [1, 2, 3, 4];
    const s: []u32 = a[..];
    var acc: u32 = 0;
    var i: usize = 0;
    var base: usize = 6;
    var n: usize = 2;
    while i < n {
        acc = acc + s[base + i];
        i = i + 1;
    }
    return acc as i32;
}
