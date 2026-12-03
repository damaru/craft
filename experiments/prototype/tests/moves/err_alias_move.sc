// expect: E002
// spec 10.2: initializing a variable with an owner moves it; freeing the source is a use after move
struct Cell {
    v: i32,
}

fn main() -> void {
    const b: own(Cell) = alloc_own(Cell);
    const c: own(Cell) = b;
    free(b);
    free(c);
}
