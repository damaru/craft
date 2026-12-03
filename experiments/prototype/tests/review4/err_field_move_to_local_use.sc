// expect: E002
// R4-01 (spec 10.2): a moved field, moved into a local, is not usable from the struct
struct Cell {
    v: i32,
}

struct Box {
    c: own(Cell),
}

fn eat(c: own(Cell)) -> void {
    free(c);
}

fn main() -> void {
    const s: own(Box) = alloc_own(Box);
    s.c = alloc_own(Cell);
    const t: own(Cell) = s.c;
    const x: i32 = s.c.v;
    free(t);
    free(s);
}
