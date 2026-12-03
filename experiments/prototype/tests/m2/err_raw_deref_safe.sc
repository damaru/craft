// expect: line 4
fn read0(p: ptr u8) -> u8 {
    var x: u8 = 0;
    x = *p;
    return x;
}
fn main() -> void {
}
