// dump: drops
// q: Q133
// Q133: trap and unreachable end the block with no successor and no drop
// points; an owner live at the trap is leaked, while a normal return drops.
fn leaks() -> i32 {
    const p: own(i32) = box(1);
    trap("boom");
}

fn unreachable_path() -> i32 {
    const q: own(i32) = box(2);
    unreachable();
}

fn normal() -> i32 {
    const r: own(i32) = box(3);
    return *r;
}

fn main() -> i32 {
    return normal();
}
