// mode: run
// exit: 1
// q: Q86
// ISS-722: a label directly before a var declaration keeps it in scope.
fn main() -> i32 {
    unsafe {
        lbl:
        var x: i32 = 1;
        return x;
    }
}
