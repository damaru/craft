// expect: E001,E002
// translation of tests/stage1/err_free_while_borrowed.sc
struct Cell {
    v: i32,
}

fn t() -> void {
    const b: own(Cell) = alloc_own(Cell);
    const r: ref(Cell) = &b;
    free(b);
    r.v;
}

fn main() -> void {
}
