// expect: E003
// translation of tests/stage1/err_shared_write.sc
struct Cell {
    v: i32,
}

fn t() -> void {
    const b: own(Cell) = alloc_own(Cell);
    const r: ref(Cell) = &b;
    r.v = 1;
}

fn main() -> void {
}
