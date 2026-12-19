// q: Q160
// trap: index -1 out of range for length 4
fn main() -> i32 {
    var a: [4]i32 = [1, 2, 3, 4];
    var i: i32 = 0 - 1;
    return a[i];
}
