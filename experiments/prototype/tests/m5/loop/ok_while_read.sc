// expect: ok
// a while loop that reads a shared borrow on every iteration
struct Cell {
    v: i32,
}

fn t() -> void {
    const b: own(Cell) = alloc_own(Cell);
    const r: ref(Cell) = &b;
    var i: i32 = 0;
    while i < 3 {
        r.v;
        i = i + 1;
    }
    free(b);
}

fn main() -> void {
    t();
}
