// mode: run
// exit: 0
// ISS-197: the accepted exit-less-loop tail shapes that the current lowering
// can emit, built and run.  (ok_while_true_tail.sc covers the same tail rule
// in an `if` branch, a `match` arm and a nested block, which type-check but
// still hit the pre-existing lowering gap for a value block whose branch
// cannot fall through -- the same E600-slice the `trap` shape of ISS-175
// reports.)
fn tail_while() -> i32 {
    while (true) {
        return 7;
    }
}

fn tail_for() -> i32 {
    for (;;) {
        return 9;
    }
}

fn tail_break_is_inner() -> i32 {
    // The unlabelled `break` binds to the inner loop; the outer `while (true)`
    // still has no exit edge.
    while (true) {
        while true {
            break;
        }
        return 6;
    }
}

fn main() -> i32 {
    if tail_while() != 7 { return 1; }
    if tail_for() != 9 { return 2; }
    if tail_break_is_inner() != 6 { return 3; }
    return 0;
}
