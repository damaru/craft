// expect: E001
// R4-02 (spec 9.3, 10.4): a call whose result is a borrow borrows its argument; untyped, the result is still tracked
struct Cell {
    v: i32,
}

fn pick(a: ref(Cell)) -> ref(Cell) {
    return a;
}

fn main() -> void {
    const b: own(Cell) = alloc_own(Cell);
    const r = pick(&b);
    free(b);
    const x: i32 = r.v;
}
