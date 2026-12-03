// expect: E002
// Q36 (spec 10.2): a field cannot be moved out of a struct, even when it is reassigned and moved again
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
    const s: own(Box) = alloc_own(Box { c: alloc_own(Cell) });
    eat(s.c);
    s.c = alloc_own(Cell);
    eat(s.c);
    free(s);
}
