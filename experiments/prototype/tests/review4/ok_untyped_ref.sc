// expect: ok
// R4-02: an untyped shared borrow is used and dropped before its owner is freed
struct Cell {
    v: i32,
}

fn pick(a: ref(Cell)) -> ref(Cell) {
    return a;
}

fn main() -> void {
    const b: own(Cell) = alloc_own(Cell);
    const r = &b;
    const x: i32 = r.v;
    free(b);
}
