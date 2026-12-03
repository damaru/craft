// expect: line 5
unsafe fn poke(x: i32) -> void;
fn main() -> void {
    var y: i32 = 0;
    poke(y);
}
