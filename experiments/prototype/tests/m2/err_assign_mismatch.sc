// expect: line 6
fn main() -> void {
    var big: u64 = 1;
    var small: u32 = 2;
    small = 3;
    big = small;
}
