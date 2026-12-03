// expect: ok
// R4-13 (spec 4.7, 10.4): reassigning a borrow variable rebinds it; it is not a write through the borrow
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
    const x: i32 = r.v;
    r = &d;
    const y: i32 = r.v;
    free(c);
    free(d);
}
