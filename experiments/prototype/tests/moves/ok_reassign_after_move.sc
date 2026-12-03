// expect: ok
// spec 10.2: the moved source is usable again once it is reassigned
struct Cell {
    v: i32,
}

fn eat(c: own(Cell)) -> void {
    free(c);
}

fn main() -> void {
    var b: own(Cell) = alloc_own(Cell);
    eat(b);
    b = alloc_own(Cell);
    b.v = 3;
    free(b);
}
