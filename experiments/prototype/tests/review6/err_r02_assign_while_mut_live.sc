// expect: error[E001]
struct Cell {
    v: i32,
}

fn eat(c: own(Cell)) -> void {
    free(c);
}

fn mk() -> own(Cell) {
    return alloc_own(Cell);
}

fn main() -> void {
    var c: own(Cell) = mk();
    const m: mut(Cell) = ^c;
    c = mk();
    m.v = 3;
    free(c);
}
