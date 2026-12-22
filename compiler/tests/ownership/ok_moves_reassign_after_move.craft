// mode: run
// q: Q43
// Port of prototype moves/ok_reassign_after_move: the moved source is usable
// again once it is reassigned.
struct Cell {
    v: i32,
}

fn eat(c: own(Cell)) -> void {
    free(c);
}

fn main() -> i32 {
    var b: own(Cell) = box(Cell { v: 1 });
    eat(b);
    b = box(Cell { v: 2 });
    b.v = 3;
    free(b);
    return 0;
}
