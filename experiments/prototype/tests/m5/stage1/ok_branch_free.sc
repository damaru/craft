// expect: ok
// translation of tests/stage1/ok_branch_free.sc
struct Cell {
    v: i32,
}

fn t(flag: bool) -> void {
    const b: own(Cell) = alloc_own(Cell);
    const r: ref(Cell) = &b;
    r.v;
    if flag {
        free(b);
    } else {
        b.v;
    }
}

fn main() -> void {
}
