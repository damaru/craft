// mode: run
// q: Q43
// Port of prototype moves/ok_reassign_after_free: after free the owner is
// reassigned, and the new allocation is used and freed.
struct Cell {
    v: i32,
}

fn main() -> i32 {
    var b: own(Cell) = box(Cell { v: 1 });
    free(b);
    b = box(Cell { v: 2 });
    b.v = 1;
    free(b);
    return 0;
}
