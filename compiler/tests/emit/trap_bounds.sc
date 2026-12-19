// q: Q160
// trap: index 7 out of range for length 4
fn main() -> i32 {
    var a: [4]i32 = [1, 2, 3, 4];
    var i: i32 = 7;
    return a[i];
}
