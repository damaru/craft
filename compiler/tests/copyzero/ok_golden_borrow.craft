// dump: hir
// q: Q77
// The operand of a borrow is a place, not a by-value read, so `&x` and `&y`
// print the local with no use mode, even for the non-Copy own(T).
fn borrows(x: i32, y: own(i32)) -> i32 {
    const p = &x;
    const q = &y;
    return *p + *q;
}
