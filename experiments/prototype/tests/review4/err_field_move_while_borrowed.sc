// expect: E001
// R4-01 (spec 10.2, 10.4): moving the whole struct s while a borrow of s is live is E001
struct Cell {
    v: i32,
}

struct Box {
    c: own(Cell),
}

fn eat(b: own(Box)) -> void {
    free(b);
}

fn main() -> void {
    const s: own(Box) = alloc_own(Box { c: alloc_own(Cell) });
    const r: ref(Box) = &s;
    eat(s);
    const x: i32 = r.c.v;
}
