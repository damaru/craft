fn main() -> i32 {
    var a: [3]i32 = [1, 2, 3];
    const s: []i32 = a[0..2];
    var i: i32 = 1;
    return s[i];
}
