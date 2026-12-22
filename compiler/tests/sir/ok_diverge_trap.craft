// dump: sir
// q: Q133
// `trap` and `unreachable` end the block with TM_TRAP; there are no
// successors and no drop edges, so an owner local before a trap is leaked.
fn explicit_trap() -> i32 {
    var p: own(i32) = box(1);
    trap("boom");
}

fn unreachable_trap() -> i32 {
    var p: own(i32) = box(2);
    unreachable();
}

fn main() -> i32 {
    return 0;
}
