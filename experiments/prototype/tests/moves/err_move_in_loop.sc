// expect: E002
// the move in the body reaches the next iteration through the back-edge
struct Cell {
    v: i32,
}

fn eat(c: own(Cell)) -> void {
    free(c);
}

fn main() -> void {
    const b: own(Cell) = alloc_own(Cell);
    var i: i32 = 0;
    while i < 2 {
        eat(b);
        i = i + 1;
    }
}
