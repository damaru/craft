// q: Q36 Q41
// Port of prototype moves/err_use_after_move: passing an owner to an own(T)
// parameter moves it; the later write through the source is E002.
// expect: E002 line 16
struct Cell {
    v: i32,
}

fn eat(c: own(Cell)) -> void {
    free(c);
}

fn main() -> i32 {
    var b: own(Cell) = box(Cell { v: 1 });
    eat(b);
    b.v = 3;
    return 0;
}
