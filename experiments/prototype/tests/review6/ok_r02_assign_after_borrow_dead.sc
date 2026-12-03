// ok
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
    const r: ref(Cell) = &c;
    const x: i32 = r.v;
    c = mk();
    eat(c);
}
