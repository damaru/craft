// expect: E114 line 6
fn main() -> void {
    var x: i32 = 0;
    if x == 0 {
        x = 1;
    } else x = 2;
}
