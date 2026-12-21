// q: Q160
// A hoisted loop guard traps at the loop condition when the unsigned bound
// exceeds the slice length; the empty case would not have entered the loop.
// trap: index 4 out of range for length 4
fn main() -> i32 {
    var a: [4]u32 = [1, 2, 3, 4];
    const s: []u32 = a[..];
    var acc: u32 = 0;
    var i: usize = 0;
    var n: usize = 6;
    while i < n {
        acc = acc + s[i];
        i = i + 1;
    }
    return acc as i32;
}
