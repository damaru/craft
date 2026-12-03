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
    var d: own(Cell) = mk();
    var r: ref(Cell) = &c;
    c = mk();
    const x: i32 = r.v;
    free(c);
    eat(d);
}
