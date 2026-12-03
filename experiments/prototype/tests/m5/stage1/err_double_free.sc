// expect: E002
// translation of tests/stage1/err_double_free.sc
struct Cell {
    v: i32,
}

fn t() -> void {
    const b: own(Cell) = alloc_own(Cell);
    free(b);
    free(b);
}

fn main() -> void {
}
