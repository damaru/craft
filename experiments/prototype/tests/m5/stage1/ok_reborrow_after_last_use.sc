// expect: ok
// translation of tests/stage1/ok_reborrow_after_last_use.sc
struct Cell {
    v: i32,
}

fn t() -> void {
    const b: own(Cell) = alloc_own(Cell);
    const r: ref(Cell) = &b;
    r.v;
    const m: mut(Cell) = ^b;
    m.v = 1;
    free(b);
}

fn main() -> void {
}
