// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// expect: E107 line 5
fn main() -> void {
    var x: i32 = 0;
    var y: i32 = 0;
    x = y = 1;
}
