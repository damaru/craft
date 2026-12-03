// expect: E002
// Q36 (spec 10.2): a field cannot be moved into a local; the local initializer is a move of the field
struct Cell {
    v: i32,
}

struct Box {
    c: own(Cell),
}

fn main() -> void {
    const s: own(Box) = alloc_own(Box { c: alloc_own(Cell) });
    const t: own(Cell) = s.c;
    t.v = 3;
    free(t);
    free(s);
}
