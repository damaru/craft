// expect: ok
// R4-13: an exclusive borrow variable is reassigned and written through
struct Cell {
    v: i32,
}

fn pick(a: ref(Cell)) -> ref(Cell) {
    return a;
}

fn main() -> void {
    const c: own(Cell) = alloc_own(Cell);
    const d: own(Cell) = alloc_own(Cell);
    var r: mut(Cell) = ^c;
    r.v = 1;
    r = ^d;
    r.v = 2;
    free(c);
    free(d);
}
