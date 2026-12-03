// expect: E001
// r is carried from one iteration into the next (the condition reads it) and conflicts with
// the exclusive borrow taken in the body
struct Cell {
    v: i32,
}

fn t() -> void {
    const b: own(Cell) = alloc_own(Cell);
    const r: ref(Cell) = &b;
    while r.v < 3 {
        const m: mut(Cell) = ^b;
        m.v = m.v + 1;
    }
    free(b);
}

fn main() -> void {
}
