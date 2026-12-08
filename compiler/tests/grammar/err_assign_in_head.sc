// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// expect: E107 line 4
fn main() -> void {
    var x: i32 = 0;
    while x = 1 {
    }
}
