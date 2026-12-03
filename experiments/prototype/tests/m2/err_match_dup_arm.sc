// expect: line 7
fn main() -> void {
    var n: i32 = 1;
    var m: i32 = 0;
    match n {
        1 => { m = 2; }
        1 => { m = 3; }
        default => { m = 4; }
    }
}
