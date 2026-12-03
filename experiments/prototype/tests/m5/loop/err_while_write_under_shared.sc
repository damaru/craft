// expect: E001
// the shared borrow r is created before the loop and used after it; the loop writes b
struct Cell {
    v: i32,
}

fn t() -> void {
    const b: own(Cell) = alloc_own(Cell);
    const r: ref(Cell) = &b;
    var i: i32 = 0;
    while i < 3 {
        b.v = i;
        i = i + 1;
    }
    r.v;
    free(b);
}

fn main() -> void {
}
