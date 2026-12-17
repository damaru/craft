// dump: sir
// q: Q149 Q133
// A call of a `diverges` function has target `none`; the call runs no drop
// sequence and no continuation block is emitted.
fn fatal() diverges {
    trap("fatal");
}

fn caller() -> i32 {
    var p: own(i32) = box(1);
    fatal();
}

fn main() -> i32 {
    return 0;
}
