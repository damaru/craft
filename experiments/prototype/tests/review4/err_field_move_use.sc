// expect: E002
// R4-01 (spec 10.2): eat(s.c) moves the own field; a later use of the field is E002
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
    eat(s.c);
    s.c.v = 1;
    free(s);
}
