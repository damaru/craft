// expect: E002
// spec 10.2: passing an owner to an own(T) parameter moves it; the later use is E002
struct Cell {
    v: i32,
}

fn eat(c: own(Cell)) -> void {
    free(c);
}

fn main() -> void {
    const b: own(Cell) = alloc_own(Cell);
    eat(b);
    b.v = 3;
}
