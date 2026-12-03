// expect: E002
// translation of tests/stage1/err_use_after_free.sc
struct Cell {
    v: i32,
}

fn t() -> void {
    const b: own(Cell) = alloc_own(Cell);
    free(b);
    b.v;
}

fn main() -> void {
}
