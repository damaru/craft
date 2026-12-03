// expect: E001
// translation of tests/stage1/err_branch_path.sc
struct Cell {
    v: i32,
}

fn t(flag: bool) -> void {
    const b: own(Cell) = alloc_own(Cell);
    const r: ref(Cell) = &b;
    if flag {
        b.v = 1;
    } else {
        r.v;
    }
    r.v;
}

fn main() -> void {
}
