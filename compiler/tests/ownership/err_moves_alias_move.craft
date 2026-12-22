// q: Q36 Q41
// Port of prototype moves/err_alias_move: initializing with an owner moves it,
// and freeing the source is a use after move (E002).
// expect: E002 line 12
struct Cell {
    v: i32,
}

fn main() -> i32 {
    const b: own(Cell) = box(Cell { v: 1 });
    const c: own(Cell) = b;
    free(b);
    free(c);
    return 0;
}
