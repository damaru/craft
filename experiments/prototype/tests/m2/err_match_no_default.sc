// expect: line 5
fn main() -> void {
    var n: i32 = 1;
    var m: i32 = 0;
    match n {
        1 => { m = 2; }
        2 => { m = 3; }
    }
}
