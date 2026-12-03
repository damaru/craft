// expect: E001
// R4-02 (spec 10.4): an untyped exclusive borrow conflicts with a shared borrow made while it is live
struct Cell {
    v: i32,
}

fn pick(a: ref(Cell)) -> ref(Cell) {
    return a;
}

fn main() -> void {
    const b: own(Cell) = alloc_own(Cell);
    const r = ^b;
    const q: ref(Cell) = &b;
    r.v = 1;
    free(b);
}
