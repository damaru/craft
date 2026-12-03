// expect: ok
// translation of tests/stage1/ok_two_shared.sc
struct Cell {
    v: i32,
}

fn t() -> void {
    const b: own(Cell) = alloc_own(Cell);
    const r1: ref(Cell) = &b;
    const r2: ref(Cell) = &b;
    r1.v;
    r2.v;
    free(b);
}

fn main() -> void {
}
