// expect: E107 line 5
fn main() -> void {
    var a: [3]i32 = [1, 2, 3];
    var i: i32 = 0;
    a[i = 1] = 2;
}
