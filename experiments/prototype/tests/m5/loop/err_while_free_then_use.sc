// expect: E002
// b is freed in the body; the use at the top of the next iteration is visible only through the back-edge
struct Cell {
    v: i32,
}

fn t() -> void {
    const b: own(Cell) = alloc_own(Cell);
    var i: i32 = 0;
    while i < 3 {
        b.v;
        free(b);
        i = i + 1;
    }
}

fn main() -> void {
}
