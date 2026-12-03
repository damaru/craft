// Q43 (R6-02b): assigning to a live owner drops the old value first; no leak
struct Cell {
    v: i32,
}

fn mk() -> own(Cell) {
    return alloc_own(Cell);
}

fn eat(c: own(Cell)) -> void {
    free(c);
}

fn main() -> void {
    var c = mk();
    c = mk();
    eat(c);
}
