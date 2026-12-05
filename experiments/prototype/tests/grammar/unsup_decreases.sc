// expect: E499 line 4
fn main() -> void {
    var n: u32 = 3;
    while n > 0 decreases(n) {
        n -= 1;
    }
}
