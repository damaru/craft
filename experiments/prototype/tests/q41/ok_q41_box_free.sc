// Q41 (R6-04): free(b) releases the own(Cell) field of the Box before the Box; no leak
struct Cell {
    v: i32,
}

struct Box {
    c: own(Cell),
}

fn main() -> void {
    const b: own(Box) = alloc_own(Box { c: alloc_own(Cell) });
    free(b);
}
