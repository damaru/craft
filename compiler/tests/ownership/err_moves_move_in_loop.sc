// q: Q82
// Port of prototype moves/err_move_in_loop: the move in the body reaches the
// next iteration through the back-edge.
// expect: E002 line 17
struct Cell {
    v: i32,
}

fn eat(c: own(Cell)) -> void {
    free(c);
}

fn main() -> i32 {
    const b: own(Cell) = box(Cell { v: 1 });
    var i: i32 = 0;
    while i < 2 {
        eat(b);
        i = i + 1;
    }
    return 0;
}
