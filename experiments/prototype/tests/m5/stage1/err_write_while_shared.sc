// expect: E001
// translation of tests/stage1/err_write_while_shared.sc
struct Cell {
    v: i32,
}

fn t() -> void {
    const b: own(Cell) = alloc_own(Cell);
    const r: ref(Cell) = &b;
    b.v = 1;
    r.v;
}

fn main() -> void {
}
