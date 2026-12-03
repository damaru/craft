// expect: E001
// R4-13 (spec 10.4): after r = &d, r borrows d; freeing d while r is used later is E001
struct Cell {
    v: i32,
}

fn pick(a: ref(Cell)) -> ref(Cell) {
    return a;
}

fn main() -> void {
    const c: own(Cell) = alloc_own(Cell);
    const d: own(Cell) = alloc_own(Cell);
    var r: ref(Cell) = &c;
    r = &d;
    free(d);
    const x: i32 = r.v;
    free(c);
}
