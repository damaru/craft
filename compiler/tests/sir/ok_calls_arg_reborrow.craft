// dump: sir
// q: Q77 Q81
// An exclusive view passed directly as a call argument is implicitly
// Reborrowed: a reserved two-phase loan on the pointee is materialised in a
// temporary and activated at the call terminator (Q77/Q81).
fn bump(x: mut(i32)) -> void {
    *x = *x + 1;
}

fn main() -> i32 {
    var a: i32 = 1;
    var m: mut(i32) = ^a;
    bump(m);
    return a;
}
