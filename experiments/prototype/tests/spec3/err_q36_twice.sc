// msg: cannot move a field out of a struct
// Q36: a field moved twice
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
    eat(s.c);
    free(s);
}
