// expect: E001
// R4-02 (spec 10.4): an untyped borrow is tracked; freeing its owner while it is live is E001
struct Cell {
    v: i32,
}

fn pick(a: ref(Cell)) -> ref(Cell) {
    return a;
}

fn main() -> void {
    const b: own(Cell) = alloc_own(Cell);
    const r = &b;
    free(b);
    const x: i32 = r.v;
}
